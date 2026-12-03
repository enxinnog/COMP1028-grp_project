#ifndef INDEX_SEARCH_H
#define INDEX_SEARCH_H
#include "inverted_index.h"

typedef struct
{
    int doc_id;
    int score;
} IndexResult;

int index_search(const InvertedIndex *index, char terms[][MAX_WORD_LEN], int term_count, SearchResult results[]);
void sort_results(IndexResult results[], int count);
#endif