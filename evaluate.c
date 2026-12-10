/*Input:  cranfield/ (1400 documents), cranfield_raw/cran.qry.xml (225 queries),
 *        cranfield_raw/cranqrel.trec.txt (relevance judgements)
 * Output: mean P@5, P@10, Recall@10, MRR on screen; per-query table in cranfield_results.csv
*/

#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<ctype.h>
#include"file_reader.h"
#include "tokenizer.h"
#include "search.h"
#include <time.h>
#define NUM_QUERIES 225 //queries in cran.qry.xml
#define NUM_DOCS 1400   //documents in the cranfield folder
static unsigned char relevant[NUM_QUERIES+1][NUM_DOCS+1];  //relevant[q][d]=1 if document d is relevant to query q
static int relevant_count[NUM_QUERIES+1];  //number of relevant documents per query

//read the relevance file (query 0 doc relevance per line). only relevance>0 counts as relevant
//returns the number of relevant pairs, or -1 on error
int load_qrels(const char *path){
    FILE *fp = fopen(path,"r");
    int q, zero, d, rel;
    int pairs=0;
    if(fp==NULL){
        printf("Cannot open %s\n",path);
        return -1;
    }
    while (fscanf(fp,"%d %d %d %d", &q, &zero,&d, &rel)==4){
        if(q<1||q>NUM_QUERIES||d<1||d>NUM_DOCS){
            continue;
        }
        if(rel>0 && relevant[q][d]==0){
            relevant[q][d]=1;
            relevant_count[q]++;
            pairs++;
        }
    }
    fclose(fp);
    return pairs;
}

#define MAX_QTEXT 1024
static char query_text[NUM_QUERIES + 1][MAX_QTEXT]; //query text, numbered 1...225 by position
static Document collection[MAX_DOCS];

//read a whole file into one malloc'd string (caller frees it). returns NULL on error
char *read_whole_file(const char *path){
    FILE *fp=fopen(path,"rb");
    long size;
    size_t got;
    char *buf;

    if(fp==NULL){
        printf("Cannot open %s\n",path);
        return NULL;
    }

    fseek(fp,0,SEEK_END);
    size=ftell(fp);
    fseek(fp,0,SEEK_SET);
    buf=malloc(size+1);
    if(buf==NULL){
        fclose(fp);
        return NULL;
    }
    got =fread(buf,1,size,fp);
    buf[got]='\0';
    fclose(fp);
    return buf;
}

//read queries file. returns amt of queries saved, or -1 on error.
//queries are numbered by position (1...225) to match the relevance file, not by <num>
//returns the number of queries saved, or -1 on error
int load_queries(const char *path){
    char *buf = read_whole_file(path);
    char *p;
    int count=0;
    if(buf==NULL){
        return -1;
    }
    p=buf;
    while((p=strstr(p,"<num>"))!=NULL){
        int id=count+1;
        char *start=strstr(p,"<title>");
        char *end;
        
        if(start==NULL){
            break;
        }
        start+=7;
        end=strstr(start, "</title>");
        if(end==NULL){
            break;
        }

        //trim spaces and newlines at both ends
        while(start<end && isspace((unsigned char)*start)){
            start++;
        }
        while(end>start && isspace((unsigned char)end[-1])){
            end--;
        }
        if(id>=1 && id<=NUM_QUERIES){
            size_t len=end - start;
            if(len>=MAX_QTEXT){
                len=MAX_QTEXT-1;
            }
            memcpy(query_text[id], start, len);
            query_text[id][len]='\0';

            //turn line breaks inside the query into spaces
            size_t w=0;
            for(size_t i=0; i<len; i++){
                char ch=query_text[id][i];
                if(ch=='\r'){
                    continue;
                }
                if (ch=='\n'){
                    ch=' ';
                }
                query_text[id][w]=ch;
                w++;
            }
            query_text[id][w]='\0';
            count++;
        }
        p=end;
    }

    free(buf);
    return count;
}

//Stage 2: run every Cranfield query with linear search and measure P@5, P@10, Recall@10 and MRR
int main (void){
    int pairs=load_qrels("cranfield_raw/cranqrel.trec.txt");
    int nq=load_queries("cranfield_raw/cran.qry.xml");
    int longest=0, longest_id=0, too_long=0;
    if(pairs<0||nq<0){
        return 1;
    }
    printf("Loaded %d relevant pairs\n",pairs);
    printf("Loaded %d queries\n",nq);
    printf("Query 1: \"%s\"\n", query_text[1]);
    printf("Query 1 has %d relevant docs\n", relevant_count[1]); 
    //find the longest query, and count queries over 255 char
    for(int q=1; q<=NUM_QUERIES; q++){
        int len=(int)strlen(query_text[q]);
        if(len>longest){
            longest=len;
            longest_id=q;
        }
        if(len>255){
            too_long++;
        }
    }
    printf("Longest query: %d characters (query %d)\n", longest, longest_id);
    printf("Queries over 255 characters: %d\n", too_long);
    //load and clean the 1400 docs
    load_stopwords("stopwords.txt");
    int n=loadDirectory("cranfield",collection, MAX_DOCS);
    if(n<=0){
        printf("No documents loaded from cranfield/\n");
        return 1;
    }
    long total_words=0;
    int empty=0;
    for(int i=0;i<n;i++){
        normalizeDocument(&collection[i]);
        total_words+=collection[i].word_count;
        if(collection[i].word_count==0){
            empty++;
            printf("Empty document: id %d (%s)\n", collection[i].doc_id, collection[i].filename);
        }
    }
    printf("Loaded %d documents, %ld words after cleaning, %d empty\n",n,total_words, empty);

    //check that IDs match file numbers
    for(int i=0; i<n; i++){
        if(collection[i].doc_id==184){
            printf("Doc 184 is file %s\n", collection[i].filename);
        }
    }
    double sum_p5=0.0, sum_p10=0.0, sum_r10=0.0, sum_rr=0.0;
    int evaluated=0;
    int terms_cut=0;
    int no_results=0;
    SearchResults res;
    Query query;

    FILE *csv=fopen("cranfield_results.csv","w");
    if(csv==NULL){
        printf("cannot create cranfield_results.csv\n");
        return 1;
    }
    fprintf(csv, "query_id,terms,relevant,matches,hits5,hits10,p5,p10,recall10,rr\n");
    search_results_init(&res);
    clock_t start=clock();
    for(int q=1; q<=NUM_QUERIES; q++){
        if(relevant_count[q]==0){ //no answers for this query: cannot be evaluated
            continue;
        }
        query_parse(query_text[q],&query);
        if(query.truncated){
            terms_cut++;
        }
        if(!search_documents(collection,n,&query,&res)){
            printf("Search failed for query %d\n",q);
            continue;
        }
        if(res.count==0){
            no_results++;
        }
        //count relevant results in the top 5 and top 10; rr=1/rank of the first relevant result
        int hits5=0, hits10=0;
        double rr=0.0;
        for(int r=0; r<res.count; r++){
            int d =res.results[r].doc_id;
            if(d>=1 && d<=NUM_DOCS && relevant[q][d]){
                if(r<5){
                    hits5++;
                }
                if(r<10){
                    hits10++;
                }
                if(rr==0.0){
                    rr=1.0/(r+1);
                }
            }
        }
        fprintf(csv, "%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f\n",q,query.term_count,relevant_count[q],res.count,hits5,hits10,hits5/5.0,hits10/10.0,(double)hits10/relevant_count[q],rr);
        //add this query's scores to the totals (means are printed at the end)
        sum_p5 += hits5/5.0;
        sum_p10 += hits10/10.0;
        sum_r10 += (double)hits10/relevant_count[q];
        sum_rr += rr;
        evaluated++;
        
    }
    double total_s = (double)(clock()-start)/CLOCKS_PER_SEC;
    
    search_results_free(&res);
    fclose(csv);
    printf("Per-query results saved to cranfield_results.csv\n");

    printf("\n=== Cranfield evaluation (linear search) ===\n");
    printf("Queries evaluated:       %d\n", evaluated);
    printf("Queries cut at 32 terms: %d\n", terms_cut);
    printf("Queries with no results: %d\n", no_results);
    printf("Mean P@5:                %.4f\n", sum_p5/evaluated);
    printf("Mean P@10:               %.4f\n", sum_p10/evaluated);
    printf("Mean Recall@10:          %.4f\n", sum_r10/evaluated);
    printf("MRR:                     %.4f\n", sum_rr/evaluated);
    printf("Total search time: %.3f s (%.3f ms per query)\n", total_s, total_s*1000.0/evaluated);
    freeDocuments(collection,n);
    return 0;
}
