#ifndef SEARCH_H
#define SEARCH_H

#include <stdio.h>
#include "file_reader.h"
#include "tokenizer.h"

#define MAX_QUERY_LEN 256 //max characters for query text
#define MAX_QUERY_TERMS 32    //max characters for each term in query

//parsed query
typedef struct {
    char text[MAX_QUERY_LEN];        //original querry
    char terms[MAX_QUERY_TERMS][MAX_WORD_LEN];        //cleaned query term
    int term_count;            //number of terms 
    int duplicates_removed;        //repeated terms removed
    long stopwords_removed;        //skipped stopwords
    int truncated;            //stores 1 if exeeds MAX_QUERY_TERMS
} Query;

//for one matching document
typedef struct {
    int doc_id;            //ID of matched document
    long score;            //total of matched term frequency
    int matched_count;        //number of unique terms that are matched
    unsigned long matched_mask;        //records which terms matched
} SearchResult;

//for one linear search
typedef struct {
    Query query;         //parsed query
    SearchResult *results;        //array of matched documents
    int count;            //number of matching document
    double seconds;        //search time
    int valid;        //stores 1 if search_documents() completes
} SearchResults;

int  query_parse(const char *text, Query *q);        //clean query text into terms
int  search_documents(const Document collection[], int doc_count, const Query *q, SearchResults *out);        //scan all documents and rank results
void search_rank(SearchResults *res);            //sort results by score, distinct matches and then ID
void search_results_init(SearchResults *res);        //empties SearchResults
void search_results_free(SearchResults *res);        //free results array and reset SearchResults
void search_print(FILE *out, const SearchResults *res, const Document collection[], int doc_count, int top_k);         //print parse query and top-k rank results

#endif
