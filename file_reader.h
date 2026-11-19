#ifndef FILE_READER_H
#define FILE_READER_H

#define MAX_WORDS 5000
#define MAX_WORD_LEN 50
#define MAX_DOCS 200

typedef struct{
    int doc_id;
    char filename[100];
    char filepath[256];
    char words[MAX_WORDS][MAX_WORD_LEN];
    int word_count;
}Document;
void processDocument(const char*filepath,Document*doc);
int loadDirectory(const char*dirpath,Document collection[],int max_docs);
void viewDocument(const char*filepath);
#endif