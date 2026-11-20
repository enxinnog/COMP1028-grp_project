#ifndef INVERTED_INDEX_H
#define INVERTED_INDEX_H

#include <stddef.h>
#include "file_reader.h"
#include "tokenizer.h"

typedef struct Posting
{
    int doc_id;
    int term_freq;
    struct Posting *next;
} Posting;

typedef struct IndexNode
{
    char *term;
    int doc_freq;
    int total_freq;
    struct Posting *postings;
    struct IndexNode *left;
    struct IndexNode *right;
} IndexNode;

typedef struct
{
    IndexNode *root;
    size_t unique_terms;
    size_t total_postings;
    size_t total_docs;
    size_t stopwords_removed;
    size_t memory_bytes;
    int num_docs;
    int built;
    double build_time;
} InvertedIndex;

void Index_Inside(InvertedIndex *index);
void index_Free(InvertedIndex *index);

int Addterm(InvertedIndex *index, const char *term, int doc_id);
int Index_addposting(InvertedIndex *index, const char *term, int doc_id, int term_freq);
const IndexNode *Index_findterm(const InvertedIndex *index, const char *term);
int Index_termfreq(const IndexNode *node, int doc_id);
int Index_build(InvertedIndex *index, collection_t *collection, const tokenize *tk);
int Index_height(const InvertedIndex *index);

void Index_traverse_inorder(const InvertedIndex *index, void (*call)(const IndexNode *, void *), void *context);
void Index_traverse_preorder(const InvertedIndex *index, void (*visit)(const IndexNode *, void *), void *context);
void Index_printterm(const IndexNode *node, int max_postings);

#endif