#ifndef SEARCH_H
#define SEARCH_H

#include <stdio.h>
#include "file_reader.h"
#include "tokenizer.h"

#define MAX_QUERY_LEN 256
#define MAX_QUERY_TERMS 32

typedef struct {
    char text[MAX_QUERY_LEN];
    char terms[MAX_QUERY_TERMS][MAX_WORD_LEN];
    int  term_count;
    int  duplicates_removed;
    long stopwords_removed;
    int  truncated;
} Query;

typedef struct {
    int           doc_id;
    long          score;
    int           matched_count;
    unsigned long matched_mask;
} SearchResult;

typedef struct {
    Query         query;
    SearchResult *results;
    int           count;
    double        seconds;
    int           valid;
} SearchResults;

int  query_parse(const char *text, Query *q);
int  search_documents(const Document collection[], int doc_count,
                      const Query *q, SearchResults *out);
void search_rank(SearchResults *res);
void search_results_init(SearchResults *res);
void search_results_free(SearchResults *res);
void search_print(FILE *out, const SearchResults *res,
                  const Document collection[], int doc_count, int top_k);

#endif
