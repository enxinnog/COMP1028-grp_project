#ifndef SEARCH_H
#define SEARCH_H

#include "config.h"
#include "document.h"
#include "tokenizer.h"
#include "index.h"

typedef struct {
    char text[MAX_QUERY_LEN];                     /* what the user typed */
    char terms[MAX_QUERY_TERMS][MAX_TERM_LEN];    /* distinct terms      */
    int  term_count;
    int  duplicates_removed;  /* e.g. "energy energy" -> 1 duplicate     */
    long stopwords_removed;   /* query words dropped as stopwords        */
    int  truncated;           /* 1 if more than MAX_QUERY_TERMS terms    */
} Query;

typedef struct {
    int           doc_id;
    long          score;
    int           matched_count;   /* distinct query terms found in doc  */
    unsigned long matched_mask;    /* bit i set => query term i matched  */
} SearchResult;

typedef struct {
    Query         query;
    SearchResult *results;         /* ALL matching docs, ranked          */
    int           count;           /* number of matching docs            */
    double        seconds;         /* CPU time of the search             */
    int           valid;           /* 1 if this holds a completed search */
} SearchResults;

/* Normalise query text with the SAME tokenizer as the documents and
 * remove duplicate terms. Returns number of distinct terms (0 = nothing
 * searchable, e.g. empty query, only punctuation or only stopwords).   */
int  query_parse(const char *text, const Tokenizer *tk, Query *q);

/* Indexed search (Experiment B). Returns 1 on success, 0 on error.
 * On success *out owns a results array: call search_results_free().    */
int  search_index(const InvertedIndex *idx, const Collection *col,
                  const Query *q, SearchResults *out);

/* Baseline linear scan (Experiment A): re-tokenises EVERY document's
 * text for this query - no index used. Same scoring and ordering, so the
 * results must be identical to search_index().                         */
int  search_linear(Collection *col, const Tokenizer *tk,
                   const Query *q, SearchResults *out);

/* Sort results by the ranking rule above (used by both searches).       */
void search_rank(SearchResults *res);

void search_results_init(SearchResults *res);
void search_results_free(SearchResults *res);

/* Print the query summary and the top_k results as a table to `out`
 * (stdout for the screen, or an open report file).                      */
void search_print(FILE *out, const SearchResults *res,
                  const Collection *col, const InvertedIndex *idx, int top_k);

#endif /* SEARCH_H */
