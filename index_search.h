#ifndef INDEX_SEARCH_H
#define INDEX_SEARCH_H
#include "inverted_index.h"

typedef struct
{
    int doc_id;
    int score;
} SearchResult;

int index_search(const InvertedIndex *index, char terms[][MAX_WORD_LEN], int term_count, SearchResult results[]);
void sort_results(SearchResult results[], int count);
#endif