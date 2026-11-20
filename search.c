
/*
 * search.c  -  Query parsing, indexed search, linear baseline, ranking
 * ----------------------------------------------------------------------
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "search.h"
#include "sort_util.h"

/* ------------------------------------------------------------------ */
/* Query parsing                                                       */
/* ------------------------------------------------------------------ */

int query_parse(const char *text, const Tokenizer *tk, Query *q)
{
    const char *cursor = text;
    char term[MAX_TERM_LEN];
    int i;

    memset(q, 0, sizeof *q);
    strncpy(q->text, text, sizeof q->text - 1);
    q->text[sizeof q->text - 1] = '\0';

    while (tokenizer_next_term(tk, &cursor, term, sizeof term,
                               &q->stopwords_removed) > 0) {
        int duplicate = 0;
        for (i = 0; i < q->term_count; i++) {     /* already have it? */
            if (strcmp(q->terms[i], term) == 0) {
                duplicate = 1;
                break;
            }
        }
        if (duplicate) {
            q->duplicates_removed++;
            continue;
        }
        if (q->term_count == MAX_QUERY_TERMS) {
            q->truncated = 1;                     /* ignore the rest  */
            break;
        }
        strcpy(q->terms[q->term_count], term);
        q->term_count++;
    }
    return q->term_count;
}

/* ------------------------------------------------------------------ */
/* Ranking                                                             */
/* ------------------------------------------------------------------ */

static int compare_results(const void *a, const void *b)
{
    const SearchResult *x = (const SearchResult *)a;
    const SearchResult *y = (const SearchResult *)b;

    if (x->score != y->score) {                   /* 1. score, high first */
        return (x->score > y->score) ? -1 : 1;
    }
    if (x->matched_count != y->matched_count) {   /* 2. more terms first  */
        return (x->matched_count > y->matched_count) ? -1 : 1;
    }
    return (x->doc_id < y->doc_id) ? -1 : (x->doc_id > y->doc_id); /* 3. */
}

void search_rank(SearchResults *res)
{
    merge_sort(res->results, (size_t)res->count, sizeof(SearchResult),
               compare_results);
}

void search_results_init(SearchResults *res)
{
    memset(res, 0, sizeof *res);
    res->results = NULL;
}

void search_results_free(SearchResults *res)
{
    free(res->results);
    search_results_init(res);
}

/* Turn the per-document accumulator arrays into a compact results array,
 * keeping only documents with score > 0, then rank them.               */
static int collect_results(SearchResults *out, int num_docs,
                           const long *score, const int *matched,
                           const unsigned long *mask)
{
    int id, n = 0;

    for (id = 1; id <= num_docs; id++) {          /* count matches  */
        if (score[id] > 0) {
            n++;
        }
    }
    out->count = n;
    out->results = NULL;
    if (n > 0) {
        out->results = (SearchResult *)malloc((size_t)n * sizeof(SearchResult));
        if (out->results == NULL) {
            out->count = 0;
            return 0;
        }
        n = 0;
        for (id = 1; id <= num_docs; id++) {
            if (score[id] > 0) {
                out->results[n].doc_id = id;
                out->results[n].score = score[id];
                out->results[n].matched_count = matched[id];
                out->results[n].matched_mask = mask[id];
                n++;
            }
        }
        search_rank(out);
    }
    out->valid = 1;
    return 1;
}

/* Allocate the three accumulator arrays (index 0 unused, IDs are 1..n). */
static int alloc_accumulators(int num_docs, long **score, int **matched,
                              unsigned long **mask)
{
    *score   = (long *)calloc((size_t)num_docs + 1, sizeof(long));
    *matched = (int *)calloc((size_t)num_docs + 1, sizeof(int));
    *mask    = (unsigned long *)calloc((size_t)num_docs + 1,
                                       sizeof(unsigned long));
    if (*score == NULL || *matched == NULL || *mask == NULL) {
        free(*score);
        free(*matched);
        free(*mask);
        return 0;
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* Experiment B: indexed search                                        */
/* ------------------------------------------------------------------ */

int search_index(const InvertedIndex *idx, const Collection *col,
                 const Query *q, SearchResults *out)
{
    clock_t start = clock();
    long *score;
    int *matched;
    unsigned long *mask;
    int i, ok;
    int num_docs = col->count;

    search_results_init(out);
    out->query = *q;
    if (!alloc_accumulators(num_docs, &score, &matched, &mask)) {
        return 0;
    }

    for (i = 0; i < q->term_count; i++) {
        const TermNode *node = index_lookup(idx, q->terms[i]);  /* O(log U) */
        const Posting *p;
        if (node == NULL) {
            continue;                       /* term not in collection   */
        }
        for (p = node->head; p != NULL; p = p->next) {   /* walk postings */
            if (p->doc_id < 1 || p->doc_id > num_docs) {
                continue;                   /* defensive: corrupt index */
            }
            score[p->doc_id] += p->freq;    /* score = sum of tf        */
            if ((mask[p->doc_id] & (1UL << i)) == 0) {
                mask[p->doc_id] |= (1UL << i);
                matched[p->doc_id]++;
            }
        }
    }

    ok = collect_results(out, num_docs, score, matched, mask);
    free(score);
    free(matched);
    free(mask);
    out->seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
    return ok;
}

/* ------------------------------------------------------------------ */
/* Experiment A: linear scan baseline (no index)                       */
/* ------------------------------------------------------------------ */

int search_linear(Collection *col, const Tokenizer *tk,
                  const Query *q, SearchResults *out)
{
    clock_t start = clock();
    long *score;
    int *matched;
    unsigned long *mask;
    char term[MAX_TERM_LEN];
    int d, i, ok;

    search_results_init(out);
    out->query = *q;
    if (!alloc_accumulators(col->count, &score, &matched, &mask)) {
        return 0;
    }

    for (d = 0; d < col->count; d++) {      /* EVERY document ...       */
        Document *doc = &col->docs[d];
        const char *cursor = document_get_text(doc);
        if (cursor == NULL) {
            continue;
        }
        /* ... EVERY word in it ...                                      */
        while (tokenizer_next_term(tk, &cursor, term, sizeof term, NULL) > 0) {
            for (i = 0; i < q->term_count; i++) {   /* ... vs each term */
                if (strcmp(term, q->terms[i]) == 0) {
                    score[doc->id]++;
                    if ((mask[doc->id] & (1UL << i)) == 0) {
                        mask[doc->id] |= (1UL << i);
                        matched[doc->id]++;
                    }
                    break;
                }
            }
        }
    }

    ok = collect_results(out, col->count, score, matched, mask);
    free(score);
    free(matched);
    free(mask);
    out->seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
    return ok;
}

/* ------------------------------------------------------------------ */
/* Display                                                             */
/* ------------------------------------------------------------------ */

void search_print(FILE *out, const SearchResults *res,
                  const Collection *col, const InvertedIndex *idx, int top_k)
{
    const Query *q = &res->query;
    int i, t, shown;

    fprintf(out, "Query            : %s\n", q->text);
    fprintf(out, "Normalised terms : ");
    for (i = 0; i < q->term_count; i++) {
        const TermNode *node = (idx != NULL) ? index_lookup(idx, q->terms[i])
                                             : NULL;
        fprintf(out, "%s%s (in %d docs)", i == 0 ? "" : ", ", q->terms[i],
                node != NULL ? node->doc_freq : 0);
    }
    fprintf(out, "\n");
    if (q->stopwords_removed > 0 || q->duplicates_removed > 0 || q->truncated) {
        fprintf(out, "Notes            : %ld stopword(s) ignored, "
                     "%d duplicate term(s) ignored%s\n",
                q->stopwords_removed, q->duplicates_removed,
                q->truncated ? ", query truncated to 32 terms" : "");
    }
    fprintf(out, "Matching docs    : %d   (search time %.6f s)\n",
            res->count, res->seconds);

    if (res->count == 0) {
        fprintf(out, "\n  No documents match this query.\n");
        return;
    }

    shown = (res->count < top_k) ? res->count : top_k;
    fprintf(out, "\nTop %d result(s):\n", shown);
    fprintf(out, "%-5s %-7s %-24s %8s  %s\n",
            "Rank", "Doc ID", "File", "Score", "Matched terms (frequency)");
    for (i = 0; i < 80; i++) {
        fputc('-', out);
    }
    fputc('\n', out);

    for (i = 0; i < shown; i++) {
        const SearchResult *r = &res->results[i];
        const Document *d = collection_get(col, r->doc_id);
        int first = 1;

        fprintf(out, "%-5d %-7d %-24.24s %8ld  ", i + 1, r->doc_id,
                d != NULL ? d->name : "?", r->score);
        for (t = 0; t < q->term_count; t++) {
            if (r->matched_mask & (1UL << t)) {
                const TermNode *node = (idx != NULL)
                                       ? index_lookup(idx, q->terms[t]) : NULL;
                fprintf(out, "%s%s", first ? "" : ", ", q->terms[t]);
                if (node != NULL) {
                    fprintf(out, "(%d)", index_term_freq(node, r->doc_id));
                }
                first = 0;
            }
        }
        fprintf(out, "\n");
        if (d != NULL) {
            fprintf(out, "%-13s \"%.60s\"\n", "", d->title);
        }
    }
}
