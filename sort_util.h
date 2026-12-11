#ifndef SORT_UTIL_H
#define SORT_UTIL_H

#include <stddef.h>

//sorts array's elements by splitting it recursively, returns 1 for success and 0 if invalid
int merge_sort(void *base, size_t count, size_t elem_size,
               int (*cmp)(const void *, const void *));

#endif
