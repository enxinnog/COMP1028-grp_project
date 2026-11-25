#include <stdio.h>
#include "file_reader.h"
#include "report.h"

int main(int argc, char*argv[]){
    static Document collection[MAX_DOCS];
    const char*folder=(argc>1)?argv[1]:"test_docs";
    int doc_count;

    //fake search results, already ranked best first
    int ids[]={3,1,2,99};
    long scores[]={9,5,5,1};

    doc_count=loadDirectory(folder,collection,MAX_DOCS);
    if(doc_count==0){
        return 0;
    }

    saveSearchResultsCsv("results.csv","renewable energy",ids,scores,4,collection,doc_count);   //normal
    saveSearchResultsCsv("results_empty.csv","quantumbanana",NULL,NULL,0,collection,doc_count); //not match
    saveSearchResultsCsv("results_quote.csv","say \"hi\",ok",ids,scores,1,collection,doc_count);    //quote+comma
    saveSearchResultsCsv("no_such_folder/result.csv","enerygy",ids,scores,4,collection,doc_count);  //error

    freeDocuments(collection,doc_count);
    return 0;
}