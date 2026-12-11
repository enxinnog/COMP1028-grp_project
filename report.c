#include "report.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "search.h"

// compares two words alphabetically
static int compareWords(const void*a, const void*b){
    return strcmp((const char*)a,(const char*)b);
}

// unique terms of one-document for the report table
// after loading an index file the words are not in memory, so ask the index instead
static int docUniqueTerms(const Document*doc,const InvertedIndex*index){
    if(doc->words==NULL && index!=NULL && index->built){
        return index_doc_unique_terms(index,doc->doc_id);
    }
    return countUniqueTerms(doc);
}

// size of one document in bytes
// an index file does not store the size, so measure the file again if it is 0
static long docFileSize(const Document*doc){
    FILE*file;
    long size;
    if(doc->file_size>0){
        return doc->file_size;
    }
    file=fopen(doc->filepath,"rb");
    if(file==NULL){
        return 0;  
    }
    fseek(file,0,SEEK_END);     // jump to the end; position is the size
    size=ftell(file);
    fclose(file);
    return (size<0)?0:size;
}

// write collection statistics to any output
// the words are not in memory after loading an index file
// unique terms and cut_documents shown n/a instead of a false 0
void writeCollectionStats(FILE*out,Document collection[],int doc_count){
    long total_terms=0;
    int empty_docs=0;
    int cut_docs=0; // document that hit the MAX_WORDS limit
    int largest=0;  // index of the biggest document so far
    int smallest=0; // index of the smallest document so far
    int i;

    if (doc_count<=0){
        fprintf(out,"No documents loaded.\n");
        return;
    }

    // one loop over all documents: add up, count, and track max/min
    for (i=0;i<doc_count;i++){
        total_terms+=collection[i].word_count;
        if(collection[i].word_count==0){
            empty_docs++;
        }
        // this document was cut at MAX_WORDS when loading
        if(collection[i].was_cut){
            cut_docs++;
        }
        if(collection[i].word_count>collection[largest].word_count){
            largest=i;
        }
        if(collection[i].word_count<collection[smallest].word_count){
            smallest=i;
        }
    }
    fprintf(out,"\n======================Collection Statistics====================\n");
    fprintf(out,"%-22s %d\n","Documents:",doc_count);
    fprintf(out,"%-22s %d\n","Empty documents:",empty_docs);
    long unique=countCollectionUniqueTerms(collection,doc_count);       // 0 mean no words are in memory
    if (unique==0 && total_terms>0){
        fprintf(out,"%-22s %s\n","Cut at MAX_WORDS:", "n/a (loaded from index file)");
    }else{
        fprintf(out,"%-22s %d\n","Cut at MAX_WORDS:",cut_docs);    
    }
    fprintf(out,"%-22s %ld\n","Total terms:",total_terms);
    if(unique==0 && total_terms>0){
        fprintf(out,"%-22s %s\n","Unique terms:","n/a (loaded from index file - see Index Statistics)");
    }else{
        fprintf(out,"%-22s %ld\n","Unique terms:",unique);
    }
    fprintf(out,"%-22s %.1f\n","Average terms/doc:",(double)total_terms/doc_count);
    fprintf(out,"%-22s %s (%d terms)\n","Largest document:",collection[largest].filename,collection[largest].word_count);
    fprintf(out,"%-22s %s (%d terms)\n","Smallest document:",collection[smallest].filename,collection[smallest].word_count);
    fprintf(out,"===============================================================\n");
}

// print collection statistics on the screen
void printCollectionStats(Document collection[],int doc_count){
    writeCollectionStats(stdout,collection,doc_count);
}

// count how many different words a document has
// copy the word, sort the copy then count how often a word differs from the one before it
int countUniqueTerms(const Document*doc){
    char (*copy)[MAX_WORD_LEN];
    int unique;
    int i;

    if (doc->words==NULL || doc->word_count==0){
        return 0;
    }

    // work on a copy, so the document's own word order is not changed
    copy=malloc((size_t)doc->word_count*sizeof*copy);
    if(copy==NULL){
        return -1;
    }
    memcpy(copy, doc->words,(size_t)doc->word_count*sizeof*copy);
    qsort(copy,(size_t)doc->word_count,sizeof*copy,compareWords);   

    unique=1;   // first word is always new
    for(i=1;i<doc->word_count;i++){
        if (strcmp(copy[i],copy[i-1])!=0){
            unique++;   //d ifferent from the previous word
        }
    }
    free(copy);
    return unique;
}

// print one row per document
// shows at most max_rows rows so big collections don't flood the console;
// the full table goes to report.csv.
void printDocumentStats(Document collection[],int doc_count,int max_rows){
    int i;
    int rows;

    if (doc_count<=0){
        printf("No documents loaded.\n");
        return;
    }
    rows=(doc_count<max_rows)?doc_count:max_rows;

    printf("\n%-5s %-30s %8s %8s %8s\n","ID","File","Terms","Unique","Bytes");
    printf("---------------------------------------------------------------\n");
    for(i=0;i<rows;i++){
        printf("%-5d %-30.30s %8d %8d %8ld\n",collection[i].doc_id,collection[i].filename,collection[i].word_count,countUniqueTerms(&collection[i]),collection[i].file_size);
    }
    if (doc_count>rows){
        printf("... %d more document(s) not shown.\n",doc_count-rows);
    }
}

// print the statistics of a single document
void printOneDocumentStats(const Document*doc){
    if (doc==NULL){
        printf("Invalid document ID.\n");
        return;
    }
    printf("\n================ Document %d ================\n",doc->doc_id);
    printf("%-15s %s\n","File:", doc->filename);
    printf("%-15s %d\n","Terms:", doc->word_count);
    printf("%-15s %d\n","Unique terms:", countUniqueTerms(doc));
    printf("%-15s %ld bytes\n","Size:", doc->file_size);
    printf("=============================================\n");
}

// count the differenct words in the whole collection
// copy all words into array and sort it, count where the word changes
long countCollectionUniqueTerms(Document collection[],int doc_count){
    char (*all)[MAX_WORD_LEN];
    long total=0;
    long pos=0; //where the next document's words go in the big list
    long unique;
    long i;
    int d;

    // how many words in total?
    for(d=0;d<doc_count;d++){
        if(collection[d].words==NULL) continue;
        total+=collection[d].word_count;
    }
    if (total==0){
        return 0;
    }

    // one big list for every word in the collection
    all=malloc((size_t)total*sizeof*all);
    if(all==NULL){
        return -1;
    }
    for (d=0;d<doc_count;d++){
        if(collection[d].words==NULL) continue;
        memcpy(all[pos],collection[d].words,(size_t)collection[d].word_count*sizeof*all);
        pos+=collection[d].word_count;
    }

    // sort, then count where the word changes
    qsort(all,(size_t)total,sizeof*all,compareWords);
    unique=1;
    for(i=1;i<total;i++){
        if (strcmp(all[i],all[i-1])!=0){
            unique++;
        }
    }
    free(all);
    return unique;
}

// save statistics as a readable text report
// return 1 on success, 0 if the file cannot be created
int saveReportTxt(const char*filename,Document collection[],int doc_count,const InvertedIndex*index){
    FILE*file;
    int i;

    file=fopen(filename,"w");   // create new / overwrite old
    if (file==NULL){
        printf("Error: Cannot create '%s'.\n",filename);
        return 0;
    }
    fprintf(file,"Document Search System - Statistics Report\n");
    writeCollectionStats(file,collection,doc_count);
    if(index!=NULL && index->built){
        writeIndexStatsFromIndex(file,index);
    }else{
        writeIndexStats(file,collection,doc_count);
    }
    

    // full table: one row per document
    fprintf(file,"\n%-5s %-35s %8s %8s %8s\n","ID","File","Terms","Unique","Bytes");
    fprintf(file,"---------------------------------------------------------------\n");
    for(i=0;i<doc_count;i++){
        fprintf(file,"%-5d %-35.35s %8d %8d %8ld\n",collection[i].doc_id,collection[i].filename,collection[i].word_count,docUniqueTerms(&collection[i],index),docFileSize(&collection[i]));
    }
    fclose(file);   // always close: save the data to disk
    printf("Report saved to '%s'.\n",filename);
    return 1;
}

// save per-document statistics as CSV
// file names are in quotes in case a name contain a comma
// index may be NULL, used for unique terms after loading a index file
static int saveReportCsvWithIndex(const char*filename,Document collection[],int doc_count,const InvertedIndex*index){
    FILE*file;
    int i;

    file=fopen(filename,"w");
    if (file==NULL){
        printf("Error: Cannot create '%s'.\n",filename);
        return 0;
    }
    fprintf(file,"doc_id,filename,terms,unique_terms,bytes\n");
    for (i=0;i<doc_count;i++){
        fprintf(file,"%d,\"%s\",%d,%d,%ld\n",collection[i].doc_id,collection[i].filename,collection[i].word_count,docUniqueTerms(&collection[i],index),docFileSize(&collection[i]));
    }
    fclose(file);
    printf("CSV saved to '%s'.\n",filename);
    return 1;
}

// save as before for other callers
int saveReportCsv(const char*filename,Document collection[],int doc_count){
    return saveReportCsvWithIndex(filename,collection,doc_count,NULL);
}

// index statistics calculated from the documents (the same numbers the inverted index must have)
// per term, and the term found in the most document
void writeIndexStats(FILE*out, Document collection[],int doc_count){
    char (*list)[MAX_WORD_LEN]; // one entry per (term,document)pair=posting
    char(*copy)[MAX_WORD_LEN];  // one document's words, for sorting
    long total=0;
    long postings=0;
    long terms=0;
    long run=0; // how many times the current term repeats
    long longest=0; // longest run so far
    long longest_at=0;  // where that run ends in the list
    long i;
    int d,w;

    for (d=0;d<doc_count;d++){
        if(collection[d].words==NULL)continue;
        total+=collection[d].word_count;
    }
    if (total==0){
        fprintf(out,"No terms in memory (documents may come from a loaded index). Load the folder again (option 1) to calculate index statistics.\n");
        return;
    }
    list=malloc((size_t)total*sizeof*list);
    copy=malloc((size_t)MAX_WORDS*sizeof*copy);
    if (list==NULL || copy==NULL){
        fprintf(out,"Error: Out of memory for index statistics.\n");
        free(list);
        free(copy);
        return;
    }

    // each document's UNIQUE terms go into one big list
    for (d=0;d<doc_count;d++){
        int n=collection[d].word_count;
        if(n==0 || collection[d].words==NULL){
            continue;
        }
        memcpy(copy,collection[d].words,(size_t)n*sizeof*copy);
        qsort(copy,(size_t)n,sizeof*copy,compareWords);
        for (w=0;w<n;w++){
            if(w==0 || strcmp(copy[w],copy[w-1])!=0){   // skip repeats in this doc
                strcpy(list[postings],copy[w]);
                postings++;
            }
        }
    }
    // sort the big list, then count terms and the longest run
    qsort(list,(size_t)postings,sizeof*list,compareWords);
    for(i=0;i<postings;i++){
        if (i==0||strcmp(list[i],list[i-1])!=0){
            terms++;        // a new term starts
            run=1;
        } else{
            run++;      // same term, another document
        }
        if (run>longest){
            longest=run;
            longest_at=i;
        }
    }
    fprintf(out,"\n=======================Index Statistics========================\n");
    fprintf(out,"%-26s %ld\n","Indexed terms:",terms);
    fprintf(out,"%-26s %ld\n","Postings (term-doc pairs):",postings);
    fprintf(out,"%-26s %.2f\n","Avg postings per term:",(double)postings/terms);
    fprintf(out,"%-26s '%s' (in %ld of %d documents)","Longest posting list:",list[longest_at],longest,doc_count);
    fprintf(out,"\n===============================================================\n");

    free(list);
    free(copy);
}

// write test inside quotes for CSV
static void writeCsvText(FILE*file,const char*text){
    fputc('"',file);
    for(;*text!='\0';text++){
        if (*text=='"'){
            fputc('"',file);    // double the quote
        }
        fputc(*text,file);
    }
    fputc('"',file);
}

// save ranked search results as CSV: query, rank, doc_id, filename, score
// doc_ids[] and scores[] must already be sorted best first
int saveSearchResultsCsv(const char*filename,const char*query,const int doc_ids[],const long scores[],int count,Document collection[],int doc_count){
    FILE*file;
    Document*doc;
    int i;

    file=fopen(filename,"w");
    if(file==NULL){
        printf("Error: Cannot create '%s'.\n",filename);
        return 0;
    }
    fprintf(file,"query,rank,doc_id,filename,score\n");    // header row
    for(i=0;i<count;i++){
        doc=findDocumentById(collection,doc_count,doc_ids[i]);  // ID->file name
        writeCsvText(file,query);
        fprintf(file,",%d,%d,",i+1,doc_ids[i]); // rank starts at 1
        writeCsvText(file,doc!=NULL?doc->filename:"?"); // "?" if ID is invalid
        fprintf(file,",%ld\n",scores[i]);
    }
    fclose(file);
    if (count==0){
        printf("No results for '%s' - saved an empty table to '%s'.\n",query,filename);
    }else{
        printf("%d result(s) saved to '%s'.\n",count,filename);
    }
    return 1;
}

// save both report files at once(for the menu)
int saveAllReports(Document collection[],int doc_count,const InvertedIndex*index){
    if(doc_count<=0){
        printf("No document loaded. Load a collection first.\n");
        return 0;
    }
    int txt_saved=saveReportTxt("report.txt",collection,doc_count,index);
    int csv_saved=saveReportCsvWithIndex("report.csv",collection,doc_count,index);
    return txt_saved&&csv_saved;
}

// save one search's ranked results as CSV (for the menu)
int exportSearchResults(const char*filename,const SearchResults*res,Document collection[],int doc_count){
    int*ids=NULL;
    long*scores=NULL;
    int i,csv_saved;

    if(res==NULL){
        return 0;
    }
    if(res->count>0){
        ids=malloc((size_t)res->count*sizeof(int));
        scores=malloc((size_t)res->count*sizeof(long));
        if(ids==NULL||scores==NULL){
            printf("Error: Out of memory while exporting results.\n");
            free(ids);
            free(scores);
            return 0;
        }
        for (i=0;i<res->count;i++){
            ids[i]=res->results[i].doc_id;
            scores[i]=res->results[i].score;
        }
    }
    csv_saved=saveSearchResultsCsv(filename,res->query.text,ids,scores,res->count,collection,doc_count);
    free(ids);
    free(scores);
    return csv_saved;
}

// one term and how many times it appears in a document
typedef struct{
    char term[MAX_WORD_LEN];
    int count;
}TermCount;

// order for the top-terms chart: higher count first, ties in alphabetical order
static int compareTermCount(const void*a,const void*b){
    const TermCount*x=(const TermCount*)a;
    const TermCount*y=(const TermCount*)b;
    if(x->count!=y->count) return (x->count>y->count)?-1:1;
    return strcmp(x->term,y->term);
}

// print the top_n most frequency terms of one document as a text bar chart (option 6)
// sort a copy of the words, count runs of the same word, then sort the counts
void writeTopTerms(FILE*out,const Document*doc,int top_n){
    char(*copy)[MAX_WORD_LEN];
    TermCount*counts;
    int n,unique,rows,max,i,b;
    
    if(out==NULL)return;
    if(doc==NULL){
        fprintf(out,"Invalid document ID.\n");
        return;
    }

    // words not in memory (document come from an index file)
    if(doc->words==NULL && doc->word_count>0){
        fprintf(out,"Top terms need the document words: load the folder again (option 1).\n");
        return;
    }

    // the document really has no words
    if (doc->words==NULL || doc->word_count==0){
        fprintf(out,"'%s' has no terms to summarise.\n",doc->filename);
        return;
    }
    if(top_n<=0) top_n=TOP_TERMS_DEFAULT;

    n=doc->word_count;
    copy=malloc((size_t)n*sizeof*copy);
    counts=malloc((size_t)n*sizeof*counts);
    if(copy==NULL||counts==NULL){
        fprintf(stderr,"Error: out of memory.\n");
        free(copy);
        free(counts);
        return;
    }

    memcpy(copy,doc->words,(size_t)n*sizeof*copy);
    qsort(copy,(size_t)n,sizeof*copy,compareWords);
    // count runs of the same word in the sorted copy
    unique=0;
    for(i=0;i<n;i++){
        if(i==0||strcmp(copy[i],copy[i-1])!=0){
            strcpy(counts[unique].term,copy[i]);
            counts[unique].count=1;
            unique++;
        }
        else{
            counts[unique-1].count++;
        }
    }
    qsort(counts,(size_t)unique,sizeof*counts,compareTermCount);

    rows=(unique<top_n)?unique:top_n;
    max=counts[0].count;
    fprintf(out,"\nTop %d term(s) in '%s' (%d terms, %d unique)\n",rows,doc->filename,n,unique);
    for(i=0;i<rows;i++){
        int bar=counts[i].count*BAR_WIDTH/max;
        if(bar==0) bar=1;
        fprintf(out,"%-15.15s ",counts[i].term);
        for(b=0;b<bar;b++)fputc('#',out);
        fprintf(out," %d\n",counts[i].count);
    }
    free(copy);
    free(counts);
}

// remember the term with longest posting list
typedef struct{
    const IndexNode*best;
}LongestCtx;

// called for every node of the tree: keep the one found in the most documents
static void findLongest(const IndexNode*node, void*context){
    LongestCtx*ctx=(LongestCtx*)context;
    if(ctx->best==NULL || node->doc_freq>ctx->best->doc_freq){
        ctx->best=node;
    }
}

// index statistics read directly from the built or loaded index
void writeIndexStatsFromIndex(FILE*out,const InvertedIndex*index){
    LongestCtx ctx={NULL};
    if(out==NULL) return;
    if(index==NULL || !index->built || index->unique_terms==0){
        fprintf(out,"No index built. Build (8) or load (10) an index first.\n");
        return;
    }
    index_traverse_inorder(index,findLongest,&ctx);

    fprintf(out,"\n=======================Index Statistics========================\n");
    fprintf(out,"%-26s %ld\n","Indexed terms:",index->unique_terms);
    fprintf(out,"%-26s %ld\n","Postings (term-doc pairs):",index->total_postings);
    fprintf(out,"%-26s %.2f\n","Avg postings per term:",(double)index->total_postings/index->unique_terms);
    fprintf(out,"%-26s '%s' (in %d of %d documents)\n","Longest posting list:",ctx.best->term,ctx.best->doc_freq,index->num_docs);
    fprintf(out,"%-26s %d\n","Tree height:",index_height(index));
    fprintf(out,"%-26s %.1f KB\n","Index memory:",index->memory_bytes/1024.0);
    fprintf(out,"\n===============================================================\n");
}
