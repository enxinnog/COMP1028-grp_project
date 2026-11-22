#ifndef SORT_UTIL_H
#define SORT_UTIL_H

#include <stddef.h>


int merge_sort(void *base, size_t count, size_t elem_size,
               int (*cmp)(const void *, const void *));

#endif 
