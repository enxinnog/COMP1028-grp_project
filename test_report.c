#include <stdio.h>
#include "file_reader.h"
#include "report.h"

int main(int argc, char*argv[]){
    static Document collection[MAX_DOCS];
    const char*folder=(argc>1)?argv[1]:"test_docs";
    int doc_count;

    doc_count=loadDirectory(folder,collection,MAX_DOCS);
    printCollectionStats(collection,doc_count);

    freeDocuments(collection,doc_count);
    return 0;
}