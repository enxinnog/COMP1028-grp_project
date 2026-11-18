

#ifndef TOKENIZER_H
#define TOKENIZER_H

#include "file_reader.h"
#define MIN_TOKEN_LEN 2    /* words shorter than this are deleted*/
#define MAX_QUERY_TOKENS 256 /*at most 256words accepted in a search*/

/*#include "tokenizer.h" to call these functions*/
void to_lowercase(char *s); /*make all letters lowercase*/
int  is_stopword(const char *word); /*check if a word is too common in search (is, the)*/
int  load_stopwords(const char *path); /*load the list of common words to ignore*/
int  tokenize(const char *text, char tokens[][MAX_WORD_LEN], int max_tokens); /*break the text to clean search words*/
void normalizeDocument(Document *doc); /*clean whole doc so its words can be put into the index*/
int normalizeQuery(const char *query, char terms[][MAX_WORD_LEN], int max_terms); /*clean search query*/


#endif