//Chan Jun Enn 20801736
//Tests saveAllReports and exportSearchResults (the two menu helpers)
#include <stdio.h>
#include "file_reader.h"
#include "tokenizer.h"
#include "search.h"
#include "report.h"

static Document collection[MAX_DOCS];

// search for one query, print the top 3, then export the results to csv
static void searchAndExport(const char*query,const char*csvname,int doc_count){
    Query q;
    SearchResults res;
    search_results_init(&res);
    query_parse(query,&q);
    if(!search_documents(collection,doc_count,&q,&res)){
        printf("Search failed for '%s'.\n",query);
        return;
    }
    search_print(stdout,&res,collection,doc_count,3);
    printf("exportSearchResults returned %d\n",exportSearchResults(csvname,&res,collection,doc_count));
    search_results_free(&res);
}

int main(int argc,char*argv[]){
    const char*folder=(argc>1)?argv[1]:"td2";

    printf("--- Test 1: save reports with no documents ---\n");
    printf("saveAllReports returned %d\n",saveAllReports(collection,0,NULL));

    int doc_count=loadDirectory(folder,collection,MAX_DOCS);
    if(doc_count==0) return 1;
    load_stopwords("stopwords.txt");
    for(int i=0;i<doc_count;i++) normalizeDocument(&collection[i]); //clean the words like the menu docs

    printf("\n--- Test 2: save reports ---\n");
    printf("saveAllReports returned %d\n",saveAllReports(collection,doc_count,NULL));

    printf("\n--- Test 3: export normal results ---\n");
    searchAndExport("solar energy","results_normal.csv",doc_count);

    printf("\n--- Test 4: export with no matches ---\n");
    searchAndExport("quantumbanana","results_none.csv",doc_count);

    printf("\n--- Test 5: export to a bad folder ---\n");
    searchAndExport("solar","no_such_folder/results.csv",doc_count);

    printf("\n--- Test 6: NULL results ---\n");
    printf("exportSearchResults returned %d\n",exportSearchResults("x.csv",NULL,collection,doc_count));

    freeDocuments(collection,doc_count);
    return 0;
}