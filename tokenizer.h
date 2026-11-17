

#ifndef TOKENIZER_H
#define TOKENIZER_H

#include "file_reader.h"
#define MIN_TOKEN_LEN 2    /* words shorter than this are deleted*/

/*#include <tokenizer.h> to call these functions*/
void to_lowercase(char *s);
int  is_stopword(const char *word);
int  load_stopwords(const char *path);
int  tokenize(const char *text, char tokens[][MAX_WORD_LEN], int max_tokens);
void normalizeDocument(Document *doc);

#endif