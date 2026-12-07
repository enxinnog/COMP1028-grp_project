//Chan Jun Enn 20801736

#ifndef FILE_READER_H
#define FILE_READER_H

#define MAX_WORDS 5000  //max words kept per document
#define MAX_WORD_LEN 50 //max word length incl. the end '\0'
#define MAX_DOCS 2000   //max document; collection must be static
#define MAX_FILENAME_LEN 256    //longest filename stored
#define MAX_PATH_LEN 512    //longest "folder/file" path stored
#define MAX_SUBDIR_DEPTH 1 //also load .txt files one folder down

//return values of processDocument()/ value of Document.status
#define DOC_NORMAL 0    //loaded and has at least one word
#define DOC_EMPTY 1 //loaded but has 0 words
#define DOC_UNREADABLE -1   //could not be opened/read; skipped, get no ID

//one loaded document
typedef struct{
    int doc_id; //unique ID, assigned in sorted file-name order
    char filename[MAX_FILENAME_LEN];    
    char filepath[MAX_PATH_LEN];    
    char (*words)[MAX_WORD_LEN];    //heap array of MAX_WORDS raw words
    int word_count; //words actually stored
    int truncated_words;    //words longer than 49 chars that were shortened
    long file_size; //size of the file in bytes
    int status; //DOC_NORMAL or DOC_EMPTY
    int was_cut;    //1 if the file had more than MAX_WORDS words
    int is_clean;   //1 after normalizeDocument() has cleaned the words

}Document;
int processDocument(const char*filepath,Document*doc);  //read one file into doc.
int loadDirectory(const char*dirpath,Document collection[],int max_docs);   //load all .txt file in dirpath and one subfolder down. Return number of document loaded.
void freeDocuments(Document collection[],int doc_count);    //free the word buffers of all loaded documents
Document*findDocumentById(Document collection[],int doc_count,int doc_id);  //return the document with this ID, or NULL if the ID is invalid
void viewDocument(const char*filepath); //print the full text of a file to the console
void previewDocument(const char*filepath,int max_lines);    //print only the first lines of a file
#endif