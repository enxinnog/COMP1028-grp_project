#ifndef FILE_READER_H
#define FILE_READER_H

#define MAX_WORDS 5000
#define MAX_WORD_LEN 50
#define MAX_DOCS 2000
#define MAX_FILENAME_LEN 256
#define MAX_PATH_LEN 512

#define DOC_NORMAL 0
#define DOC_EMPTY 1
#define DOC_UNREADABLE -1

typedef struct{
    int doc_id;
    char filename[MAX_FILENAME_LEN];
    char filepath[MAX_PATH_LEN];
    char (*words)[MAX_WORD_LEN];
    int word_count;
    int truncated_words;
    long file_size;
    int status;

}Document;
int processDocument(const char*filepath,Document*doc);
int loadDirectory(const char*dirpath,Document collection[],int max_docs);
void freeDocuments(Document collection[],int doc_count);
Document*findDocumentById(Document collection[],int doc_count,int doc_id);
void viewDocument(const char*filepath);
#endif