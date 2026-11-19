#ifndef INVERTED_INDEX_H
#define INVERTED_INDEX_H

#include <stddef.h>
#include "file_reader.h"

struct Posting
{
    int doc_id;
    int term_freq;
    struct Posting *next;
}

struct IndexNode
{
    char *term;
    int doc_freq;
    int total_freq;
    struct Posting *postings;
    struct IndexNode *next;
}

struct InvertedIndex
{
    struct IndexNode *head;
    size_t unique_terms;
    size_t total_postings;
    size_t total_occurrences;
}

struct InvertedIndex *
createIndex(void);
void freeIndex(struct InvertedIndex *index);

int addterm(struct InvertedIndex *index, const char *term, int doc_id);
int buildIndexfromDocuments(struct InvertedIndex *index, const struct Document *doc);
int buildIndexfromCollection(struct InvertedIndex *index, const Document collection[], int num_docs);

const struct IndexNode *findTerm(const struct InvertedIndex *index, const char *term);
size_t estimateIndexMemoryBytes(const struct InvertedIndex *index);

#endif