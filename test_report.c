#include <stdio.h>
#include "file_reader.h"
#include "report.h"

int main(int argc, char*argv[]){
    static Document collection[MAX_DOCS];
    const char*folder=(argc>1)?argv[1]:"test_docs";
    int doc_count;
    int id;

    doc_count=loadDirectory(folder,collection,MAX_DOCS);
    printCollectionStats(collection,doc_count);
    
    if(doc_count==0){
            return 0;
        }
        
    printf("\n Enter a document ID to see its statistics (1-%d):",doc_count);
    if (scanf("%d",&id)!=1){
        printf("Invalid input. Please enter a number.\n");
    } else{
        printOneDocumentStats(findDocumentById(collection,doc_count,id));
    }
    

    freeDocuments(collection,doc_count);
    return 0;
}