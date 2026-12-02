#ifndef INVERTED_INDEX_H
#define INVERTED_INDEX_H

#include <stddef.h>
#include "file_reader.h"
#include "tokenizer.h"

typedef struct Posting
{
    int doc_id;    // which document
    int term_freq; // how many time it appears
    struct Posting *next;
} Posting;

typedef struct IndexNode
{
    char *term;
    int doc_freq; // docs containing it
    long total_freq;
    Posting *head;
    Posting *tail;
    struct IndexNode *left;
    struct IndexNode *right;
} IndexNode;

typedef struct
{
    IndexNode *root;
    long unique_terms;
    long total_postings;
    long total_terms;
    size_t memory_bytes;
    int *doc_unique_terms;

    int num_docs;
    int built;
    double build_time;
} InvertedIndex;

void index_init(InvertedIndex *index);
void index_free(InvertedIndex *index);

int index_add_term(InvertedIndex *index, const char *term, int doc_id);
int index_add_posting(InvertedIndex *index, const char *term, int doc_id, int term_freq);
int index_build(InvertedIndex *index, Document collection[], int doc_count);

const IndexNode *index_find_term(const InvertedIndex *index, const char *term);
int index_term_freq(const IndexNode *node, int doc_id);
int index_doc_unique_terms(const InvertedIndex *index, int doc_id);
int index_height(const InvertedIndex *index);

void index_traverse_inorder(const InvertedIndex *index, void (*visit)(const IndexNode *, void *), void *context);
void index_traverse_preorder(const InvertedIndex *index, void (*visit)(const IndexNode *, void *), void *context);
void index_print_term(const IndexNode *node, int max_postings);

#endif