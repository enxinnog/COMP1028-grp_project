//Tests report.c with REAL search results from search.c
#include <stdio.h>
#include <stdlib.h>
#include "file_reader.h"
#include "tokenizer.h"
#include "search.h"
#include "report.h"

static Document collection[MAX_DOCS];

// search for one query, print the top 5, copy the ID and scores into arrays
// and save with saveSearchResultsCsv()
static void searchAndExport(const char*query,const char*csvname,int doc_count){
    Query q;
    SearchResults res;
    search_results_init(&res);
    query_parse(query,&q);
    if(!search_documents(collection,doc_count,&q,&res)){
        printf("Search failed for '%s'\n",query);
        return;
    }
    search_print(stdout,&res,collection,doc_count,5);
    // saveSearchResultsCsv() needs plain arrays, so copy the id and scores out the results
    int*ids=NULL;
    long*scores=NULL;
    if(res.count>0){
        ids=malloc(res.count*sizeof(int));
        scores=malloc(res.count*sizeof(long));
        if(ids==NULL||scores==NULL){
            printf("Out of memory.\n");
            free(ids);free(scores);
            search_results_free(&res);
            return;
                
        }
        for(int i=0;i<res.count;i++){
            ids[i]=res.results[i].doc_id;
            scores[i]=res.results[i].score;
        }
    }
    saveSearchResultsCsv(csvname,query,ids,scores,res.count,collection,doc_count);
    free(ids);
    free(scores);
    search_results_free(&res);
}

int main(int argc, char*argv[]){
    const char*folder=(argc>1)?argv[1]:"td2";
    int doc_count=loadDirectory(folder,collection,MAX_DOCS);
    if(doc_count==0) return 1;
    if(load_stopwords("stopwords.txt")==0)printf("Warning: no stopwords loaded.\n");
    for(int i=0;i<doc_count;i++) normalizeDocument(&collection[i]);
    
    printf("\n--- Test 1: normal query ---\n");
    searchAndExport("solar energy", "results_normal.csv",doc_count);
    printf("\n--- Test 2: no matches ---\n");
    searchAndExport("quantumbanana","results_none.csv",doc_count); 
    printf("\n--- Test 3: empty query ---\n");
    searchAndExport("","result_empty.csv",doc_count);
    printf("\n--- Test 4: bad output folder ---\n");
    searchAndExport("solar","no_such_folder/results.csv",doc_count);

    saveReportTxt("report.txt",collection,doc_count,NULL);
    freeDocuments(collection,doc_count);
    return 0;

}
