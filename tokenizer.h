#ifndef TOKENIZER_H
#define TOKENIZER_H
#include "file_reader.h"
#define MIN_TOKEN_LEN 2     /*words shorter than this are deleted*/
#define MAX_QUERY_TOKENS 256 /*at most 256 words accepted in a search*/

/*#include "tokenizer.h" to call these functions*/
void to_lowercase(char *s); /*make all letters lowercase*/
int is_stopword(const char *word); /*check if a word is too common*/
int load_stopwords(const char *path); /*load the list of common words to ignore*/
int tokenize(const char *text, char tokens[][MAX_WORD_LEN],int max_tokens); /*break the text to clean search words */
void normalizeDocument(Document *doc); /*clean whole doc so its words can be put into the index*/
int normalizeQuery(const char *query, char terms[][MAX_WORD_LEN], int max_terms); /*clean search query*/
//what was removed while cleaning a query (for messages to the user)
typedef struct{
    long stopwords_removed; //common words skipped
    int duplicates_removed;  //repeated words skipped
    int truncated;          //1 if some words were dropped because max_terms was reached
}QueryStats;

//same cleaning as normalizeQuery, but also fills in stats (stats may be NULL)
int normalizeQueryStats(const char *query, char terms[][MAX_WORD_LEN], int max_terms, QueryStats *stats);

#endif