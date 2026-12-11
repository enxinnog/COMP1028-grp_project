//Chan Jun Enn 20801736
#include <stdio.h>
#include "file_reader.h"

int main(int argc,char*argv[]){
    static Document collection[MAX_DOCS];   //static: ~1.6MB, too big for the stack
    //folder from the command line, or "test_docs" if non was give
    const char*folder=(argc>1)?argv[1]:"test_docs";
    int doc_count;
    int total_words=0;
    int i,id;
    Document*doc;

    printf("Loading folder: %s\n\n",folder);
    doc_count=loadDirectory(folder,collection,MAX_DOCS);

    //nothing loaded (missing folder or no .txt files): stop
    if (doc_count==0){
        printf("No documents loaded.\n");
        return 0;
    }

    //list every loaded document
    printf("\n%-4s %-25s %8s %8s\n","ID","File name","Words","Bytes");
    printf("---------------------------------------------------\n");
    for(i=0;i<doc_count;i++){
        printf("%-4d %-25s %8d %8ld\n",collection[i].doc_id,collection[i].filename,collection[i].word_count,collection[i].file_size);
        total_words+=collection[i].word_count;
    }
    printf("Total: %d document(s), %d word(s)\n",doc_count,total_words);



    //view one document; check for non-numbers and invalid IDs
    printf("\nEnter a document ID to view (1-%d):",doc_count);
    if(scanf("%d",&id)!=1){
        printf("Invalid input.\n");
    }else{
        doc=findDocumentById(collection,doc_count,id);
        if(doc==NULL){
            printf("Document ID %d does not exist.\n",id);
        }else {
            viewDocument(doc->filepath);
        }
    }

    freeDocuments(collection,doc_count);    //release all word buffers
    printf("Memory freed. Test run finished.\n");
    return 0;
}