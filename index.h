#ifndef INDEX_FILE_H
#define INDEX_FILE_H
#include "inverted_index.h"

int index_save(const InvertedIndex *index, const Document collection[], int doc_count, const char *path);
int index_load(InvertedIndex *index, Document collection[], int max_docs, const char *path);

#endif