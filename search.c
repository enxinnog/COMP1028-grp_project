#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "search.h"
#include "sort_util.h"

//return the index of term or -1 if not found
static int find_query_term_index(const Query *q, const char *term)
{
    int i;

    for (i = 0; i < q->term_count; i++) {
        if (strcmp(q->terms[i], term) == 0) {
            return i;
        }
    }
    return -1;
}

//sort result by high score first, then more distinct terms and then doc_id
static int compare_results(const void *a, const void *b)
{
    const SearchResult *ra = (const SearchResult *)a;
    const SearchResult *rb = (const SearchResult *)b;

    if (ra->score != rb->score) {
        return (ra->score > rb->score) ? -1 : 1;
    }
    if (ra->matched_count != rb->matched_count) {
        return (ra->matched_count > rb->matched_count) ? -1 : 1;
    }
    if (ra->doc_id != rb->doc_id) {
        return (ra->doc_id < rb->doc_id) ? -1 : 1;
    }
    return 0;
}

//return a single-bit mask or 0 if out of range
static unsigned long term_bit_mask(int term_idx)
{
    if (term_idx < 0 || (size_t)term_idx >= sizeof(unsigned long) * 8) {
        return 0UL;
    }
    return 1UL << term_idx;
}
//count number of distinct matched query terms
static int count_set_bits(unsigned long mask)
{
    int count = 0;

    while (mask != 0UL) {
        count += (int)(mask & 1UL);
        mask >>= 1;
    }
    return count;
}

//free the results array and reset the counters
static void reset_results_payload(SearchResults *res)
{
    free(res->results);
    res->results = NULL;
    res->count = 0;
    res->seconds = 0.0;
    res->valid = 0;
}

//initialize a SearchResults struct before use
void search_results_init(SearchResults *res)
{
    if (res == NULL) {
        return;
    }
    memset(&res->query, 0, sizeof(res->query));
    res->results = NULL;
    res->count = 0;
    res->seconds = 0.0;
    res->valid = 0;
}

//free memory of SearchResults struct
void search_results_free(SearchResults *res)
{
    if (res == NULL) {
        return;
    }
    reset_results_payload(res);
}

//parse query using the same normalization and stopword rules as documents
int query_parse(const char *text, Query *q)
{
    QueryStats stats;
    
    if(q==NULL){
        return 0;
    }
    memset(q,0,sizeof(*q));
    if(text==NULL){
        return 0;
    }
    snprintf(q->text, sizeof(q->text), "%s", text);

    //same cleaning rules as documents
    q->term_count=normalizeQueryStats(q->text, q->terms, MAX_QUERY_TERMS, &stats);
    q->stopwords_removed=stats.stopwords_removed;
    q->duplicates_removed=stats.duplicates_removed;
    q->truncated=stats.truncated;

    return q->term_count;
}

//sort matched documents using merge_sort
void search_rank(SearchResults *res)
{
    if (res == NULL || res->results == NULL || res->count < 2) {
        return;
    }
    (void)merge_sort(res->results, (size_t)res->count, sizeof(SearchResult), compare_results);
}

//pack documents into array and rank them
static int build_matched_results(const long *scores, const unsigned long *masks, const Document collection[], int doc_count, SearchResults *out)
{
    int i;
    int match_count = 0;
    SearchResult *list = NULL;

    for (i = 0; i < doc_count; i++) {
        if (scores[i] > 0) {
            match_count++;
        }
    }

    if (match_count > 0) {
        list = (SearchResult *)malloc((size_t)match_count * sizeof(SearchResult));
        if (list == NULL) {
            return 0;
        }
        match_count = 0;
        for (i = 0; i < doc_count; i++) {
            if (scores[i] > 0) {
                list[match_count].doc_id = collection[i].doc_id;
                list[match_count].score = scores[i];
                list[match_count].matched_mask = masks[i];
                list[match_count].matched_count = count_set_bits(masks[i]);
                match_count++;
            }
        }
    }

    free(out->results);
    out->results = list;
    out->count = match_count;
    out->valid = 1;
    search_rank(out);
    return 1;
}

//run linear search on loaded documents and store ranked matches
int search_documents(const Document collection[], int doc_count, const Query *q, SearchResults *out)
{
    clock_t start_time;
    long *scores = NULL;
    unsigned long *masks = NULL;
    int d;
    int w;

    if (collection == NULL || q == NULL || out == NULL) {
        return 0;
    }

    start_time = clock();
    out->query = *q;

    if (doc_count <= 0 || q->term_count <= 0) {
        reset_results_payload(out);
        out->valid = 1;
        out->seconds = (double)(clock() - start_time) / CLOCKS_PER_SEC;
        return 1;
    }

    //temporary per document score
    scores = (long *)calloc((size_t)doc_count, sizeof(long));
    masks = (unsigned long *)calloc((size_t)doc_count, sizeof(unsigned long));
    if (scores == NULL || masks == NULL) {
        free(scores);
        free(masks);
        return 0;
    }

    //scan each document word by word and count frequencies of matches
    for (d = 0; d < doc_count; d++) {
        int limit = collection[d].word_count;
        if (limit > MAX_WORDS) {
            limit = MAX_WORDS;
        }
        if (collection[d].words == NULL) {
            continue;
        }
        for (w = 0; w < limit; w++) {
            int term_idx = find_query_term_index(q, collection[d].words[w]);
            if (term_idx >= 0) {
                scores[d] += 1L;
                masks[d] |= term_bit_mask(term_idx);
            }
        }
    }

    if (!build_matched_results(scores, masks, collection, doc_count, out)) {
        free(scores);
        free(masks);
        return 0;
    }

    out->seconds = (double)(clock() - start_time) / CLOCKS_PER_SEC;
    free(scores);
    free(masks);
    return 1;
}

//print parsed query summary and top_k results 
void search_print(FILE *out, const SearchResults *res, const Document collection[], int doc_count, int top_k)
{
    int limit;
    int i;

    if (out == NULL || res == NULL) {
        return;
    }

    fprintf(out, "\nQuery: \"%s\"\n", res->query.text);
    fprintf(out, "Parsed terms (%d): ", res->query.term_count);
    if (res->query.term_count == 0) {
        fprintf(out, "(none)");
    } else {
        for (i = 0; i < res->query.term_count; i++) {
            fprintf(out, "%s%s", (i == 0) ? "" : ", ", res->query.terms[i]);
        }
    }
    fprintf(out, " | duplicates removed: %d | stopwords removed: %ld\n",
            res->query.duplicates_removed, res->query.stopwords_removed);

    if (!res->valid || res->count <= 0) {
        fprintf(out, "No matching documents found.\n");
        return;
    }

    limit = (top_k > 0 && top_k < res->count) ? top_k : res->count;
    fprintf(out, "Matches: %d (showing top %d, %.6f s)\n",
            res->count, limit, res->seconds);
    fprintf(out, "%-6s %-8s %-8s %-8s %-25s\n",
            "Rank", "DocID", "Score", "Matched", "File name");
    fprintf(out, "---------------------------------------------------------------\n");

    for (i = 0; i < limit; i++) {
        const SearchResult *r = &res->results[i];
        const char *name = "(unknown)";
        const Document *doc = findDocumentById((Document *)collection,
                                               doc_count, r->doc_id);

        if (doc != NULL) {
            name = doc->filename;
        }
        fprintf(out, "%-6d %-8d %-8ld %-8d %-25s\n",
                i + 1, r->doc_id, r->score, r->matched_count, name);
    }
}
