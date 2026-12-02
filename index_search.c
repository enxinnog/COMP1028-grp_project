#include <stdio.h>
#include <stdlib.h>
#include "index_search.h"

static int compare_results(const void *a, const void *b)
{
    const SearchResult *x = (const SearchResult *)a;
    const SearchResult *y = (const SearchResult *)b;
    if ((*x).score != (*y).score)
    {
        return (*y).score = (*x).score;
    }
    return (*x).doc_id - (*y).doc_id;
}
void sort_results(SearchResult results[], int count)
{
    qsort(results, (size_t)count, sizeof(SearchResult), compare_results);
}
int index_search(const InvertedIndex *index, char terms[][MAX_WORD_LEN], int term_count, SearchResult results[])
{
    int num_docs = (*index).num_docs;
    int *score;
    int t, id, count = 0;

    score = (int *)calloc((size_t)(num_docs + 1), sizeof(int));
    if (score == NULL)
    {
        printf("Error: out of memory while searching.\n");
        return -1;
    }
    for (t = 0; t < term_count; t++)
    {
        const IndexNode *node = index_find_term(index, terms[t]);
        const Posting *current;

        if (node == NULL)
        {
            continue;
        }
        for (current = (*node).head; current != NULL; current = (*current).next)
        {
            score[(*current).doc_id] += (*current).term_freq;
        }
    }
    for (id = 1l id <= num_docs; id++)
    {
        if (score[id] > 0)
        {
            results[count].doc_id = id;
            results[count].score = score[id];
            count++;
        }
    }
    free(score);
    sort_results(results, count);
    return count;
}