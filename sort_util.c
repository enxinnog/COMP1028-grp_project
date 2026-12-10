#include <stdlib.h>
#include <string.h>
#include "sort_util.h"

//split and merge sorted halves to tmp
static void merge_sort_rec(char *a, char *tmp, size_t lo, size_t hi,
                           size_t sz, int (*cmp)(const void *, const void *))
{
    size_t mid, i, j, k;

    if (hi - lo < 2) {
        return;
    }
    mid = lo + (hi - lo) / 2;
    merge_sort_rec(a, tmp, lo, mid, sz, cmp);
    merge_sort_rec(a, tmp, mid, hi, sz, cmp);

    //merge sorted subarrays
    i = lo;
    j = mid;
    k = lo;
    while (i < mid && j < hi) {
        if (cmp(a + i * sz, a + j * sz) <= 0) {
            memcpy(tmp + k * sz, a + i * sz, sz);
            i++;
        } else {
            memcpy(tmp + k * sz, a + j * sz, sz);
            j++;
        }
        k++;
    }
  //copy any remaining elements
    if (i < mid) {
        memcpy(tmp + k * sz, a + i * sz, (mid - i) * sz);
        k += mid - i;
    }
    if (j < hi) {
        memcpy(tmp + k * sz, a + j * sz, (hi - j) * sz);
    }
    memcpy(a + lo * sz, tmp + lo * sz, (hi - lo) * sz);
}

//allocate temporary merge buffer and sort base
int merge_sort(void *base, size_t count, size_t elem_size,
               int (*cmp)(const void *, const void *))
{
    char *tmp;

    if (count < 2) {
        return 1;
    }
    if (base == NULL || cmp == NULL || elem_size == 0) {
        return 0;
    }
    tmp = (char *)malloc(count * elem_size);
    if (tmp == NULL) {
        return 0;
    }
    merge_sort_rec((char *)base, tmp, 0, count, elem_size, cmp);
    free(tmp);
    return 1;
}
