//Stage 3: benchmark: linear vs index search on the BBC Sport dataset (bbcsport_flat)

#include <stdio.h>
#include<time.h>
#include"file_reader.h"
#include"inverted_index.h"
#include"search.h"
#include"index_search.h"

#define REPEATS 1000 //run each query this many times, then average
#define INDEX_REPEATS 100000 //idex search is much faster so it needs more runs to measure

static Document collection[MAX_DOCS];
static IndexResult idx_results[MAX_DOCS];

static const char *folders[]={"bbcsport_flat"};
#define NUM_FOLDERS 1

static const char *queries[]={
    "football",
    "match",
    "javelin",
    "world cup final",
    "quantumbanana",
    "six-nations",
    "goal goal"
};
#define NUM_QUERIES 7

int main(void){
    FILE *csv;
    int f,i,r;

    if(load_stopwords("stopwords.txt")==0){
        printf("Warning: no stopwords loaded.\n");
    }
    csv=fopen("benchmark_stage3.csv","w");
    if(csv==NULL){
        printf("Error: cannot create benchmark_stage3.csv\n");
        return 1;
    }
    fprintf(csv,"folder,documents,unique_terms,postings,build_s,query,terms,matches,linear_ms,index_ms,speedup,same_results\n");
    
    for(f=0; f<NUM_FOLDERS; f++){
        InvertedIndex index;
        int n=loadDirectory(folders[f], collection, MAX_DOCS);
        if(n==0){
            printf("Error: no documents loaded from %s\n", folders[f]);
            continue;
        }
        //build index: cleans every doc with normalizeDocument()
        index_init(&index);
        if(!index_build(&index, collection, n)){
            freeDocuments(collection,n);
            continue;
        }
        printf("\n===== %s: %d documents =====\n",folders[f],n);
        printf("Index build: %.3f s | unique terms %ld | postings %ld | memory %.1fKB\n",index.build_time, index.unique_terms, index.total_postings, index.memory_bytes/1024.0);
        printf("%-28s %-5s %-7s %-11s %-11s %-9s %s\n", "Query","Terms","Matches", "Linear(ms)", "Index(ms)", "Speed-up", "Same?");
        
        for (i=0; i<NUM_QUERIES; i++){
            Query q;
            SearchResults res;
            clock_t start;
            double linear_ms, index_ms, speedup;
            int idx_count=0;
            int same;

            query_parse(queries[i],&q);
            search_results_init(&res);
            
            /*Experiment A: linear search*/
            start=clock();
            for(r=0; r<REPEATS; r++){
                search_documents(collection,n,&q,&res);
            }
            linear_ms=(double)(clock()-start)/CLOCKS_PER_SEC * 1000.0/REPEATS;
            
            /*Experiment B: index search*/
            start=clock();
            for (r=0; r<INDEX_REPEATS; r++){
                idx_count = index_search(&index, q.terms, q.term_count, idx_results);
            }
            index_ms=(double)(clock()-start)/CLOCKS_PER_SEC * 1000.0/INDEX_REPEATS;

            //check: both searches must find the same nbr of docs, with the same scores in the top 10
            same=(idx_count==res.count);
            for(int k=0; same && k<res.count && k<10;k++){
                if(idx_results[k].score != res.results[k].score){
                    same=0;
                }
            }
            speedup=(index_ms>0.0)? linear_ms/index_ms:0.0;


            printf("%-28s %-5d %-7d %-11.4f %-11.5f %-9.1f %s\n",queries[i],q.term_count,res.count,linear_ms, index_ms, speedup, same? "yes":"NO");
            fprintf(csv,"%s,%d,%ld,%ld,%.4f,%s,%d,%d,%.4f,%.5f,%.1f,%s\n",folders[f],n,index.unique_terms, index.total_postings, index.build_time, queries[i], q.term_count, res.count, linear_ms, index_ms,speedup,same?"yes":"no");
            search_results_free(&res);
        }
        index_free(&index);
        freeDocuments(collection,n);
    }
    fclose(csv);
    printf("\nResults saved to benchmark_stage3.csv\n");
    return 0;
}

