#include <stdio.h>
#include "file_reader.h"
#include "tokenizer.h"
#include "report.h"

int main(int argc, char*argv[]){
    static Document collection[MAX_DOCS];
    const char*folder=(argc>1)?argv[1]:"test_docs";
    int doc_count;
    int id;
    int i;

    doc_count=loadDirectory(folder,collection,MAX_DOCS);
    if(doc_count==0){
        printf("No documents loaded.\n");
        return 0;
    }
    
    printf("\n---BEFORE tokenizing (raw words) ---");
    printCollectionStats(collection,doc_count);
    
    //clean every document(lowercase, no punctuation, no stopwords)
    load_stopwords("stopwords.txt");
    for(i=0;i<doc_count;i++){
        normalizeDocument(&collection[i]);
    }

    printf("\n---AFTER tokenizing (real terms) ---");
    printCollectionStats(collection,doc_count);
    writeIndexStats(stdout,collection,doc_count);
    
    saveReportTxt("report.txt",collection,doc_count,NULL);
    saveReportCsv("report.csv",collection,doc_count);
    saveReportTxt("no_such_folder/report.txt",collection,doc_count,NULL);
    //ask for one document instead of printing a long table
    printf("\nEnter a document ID to see its statistics (1-%d):",doc_count);
    if (scanf("%d",&id)!=1){
        printf("Invalid input. Please enter a number.\n");
    } else{
        printOneDocumentStats(findDocumentById(collection,doc_count,id));
    }
    

    freeDocuments(collection,doc_count);
    return 0;
}