#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "index_search.h"
#define MAX_QUERIES 1000
#define MAX_QUERY_LEN 512
#define MIN_TIMING_SEC 0.2
#define MAX_REPEATS 1000

static Document collection[MAX_DOCS];
static int linear_search(Document docs[], int doc_count, char terms[][MAX_WORD_LEN], int term_count, SearchResult results[])
{
    int d, w, t, count = 0;
    for (d = 0; d < doc_count; d++)
    {
        int score = 0;
        for (w = 0; w < docs[d].word_count; w++)
        {
            for (t = 0; t < term_count; t++)
            {
                if (strcmp(docs[d].words[w], terms[t]) == 0)
                {
                    score++;
                    break;
                }
            }
        }
        if (score > 0)
        {
            results[count].doc_id = docs[d].doc_id;
            results[count].score = score;
            count++;
        }
    }
    sort_results(results, count);
    return count;
}
static double time_search(int use_index, const InvertedIndex *index, int doc_count, char terms[][MAX_WORD_LEN], int term_count, SearchResult results[], int *count)
{
    clock_t start = clock();
    double elapsed;
    int runs = 0;

    do
    {
        if (use_index)
        {
            *count = index_search(index, terms, term_count, results);
        }
        else
        {
            *count = linear_search(collection, doc_count, terms, term_count, results);
        }
        runs++;
        elapsed = (double)(clock() - start) / CLOCKS_PER_SEC;
    } while (elapsed < MIN_TIMING_SEC && runs < MAX_REPEATS);
    return elapsed / runs;
}
static int same_results(SearchResult a[], int count_a, SearchResult b[], int count_b)
{
    int i;
    if (count_a != count_b)
    {
        return 0;
    }
    for (i = 0; i < count_a; i++)
    {
        if (a[i].doc_id != b[i].doc_id || a[i].score != b[i].score)
        {
            return 0;
        }
    }
    return 1;
}
int main(int argc, char *argv[])
{
    InvertedIndex index;
    FILE *qfile, *csv;
    char line[MAX_QUERY_LEN];
    char terms[MAX_QUERY_TOKENS][MAX_WORD_LEN];
    SearchResult *res_a, *res_b;
    int doc_count, timed = 0, agree = 0;
    long total_words = 0;
    double sum_a = 0;
    sum_b = 0, worst_a = 0, worst_b = 0;
    int i;

    if (argc != 3)
    {
        printf("Usage: %s <documents folder> <query file>\n", argv[0]);
        return 1;
    }
    load_stopwords("stopwords.txt");
    doc_count = loadDirectory(argv[1], collection, MAX_DOCS);
    if (doc_count == 0)
    {
        return 1;
    }
    index_init(&index);
    if (!index_build(&index, collection, doc_count))
    {
        return 1;
    }
    for (i = 0; i < doc_count; i++)
    {
        total_words += collection[i].word_count;
    }
    res_a = (SearchResult *)malloc((size_t)doc_count * sizeof(SearchResult));
    res_b = (SearchResult *)malloc((size_t)doc_count * sizeof(SearchResult));
    qfile = fopen(argv[2], "r");
    if (res_a == NULL || res_b == NULL || qfile == NULL)
    {
        printf("Error: cannot open query file '%s' (or out of memory)\n", argv[2]);
        free(res_a);
        free(res_b);
        index_free(&index);
        freeDocuments(collection, doc_count);
        return 1;
    }
    csv = fopen("benchmark.csv", "w");
    if (csv != NULL)
    {
        fprintf(csv, "query, matches, linear_ms, index_ms, speedup, same_results\n");
    }
    printf("\n%-28s %8s %12s %9s %5s\n", "Query", "Matches", "A: no index", "B: index", "Speed-up", "Same");
    printf("%-28s %8s %12s %12s %9s %5s\n", "", "", "(ms)", "(ms)", "", "");
    printf("---------------------------------------------------------------------------------------------\n");

    while (fgets(line, sizeof(line), qfile) != NULL && timed < MAX_QUERIES)
    {
        int term_count, count_a, count_b, same;
        double time_a, time_b;

        line[strcspn(line, "\r\n")] = '\0';
        term_count = normalizeQuery(line, terms, MAX_QUERY_TOKENS);
        if (term_count == 0)
        {
            continue;
        }
        time_a = time_search(0, &index, doc_count, terms, term_count, res_a, &count_a);
        time_b = time_search(1, &index, doc_count, terms, term_count, res_b, &count_b);
        same = same_results(res_a, count_a, res_b, count_b);

        timed++;
        agree += same;
        sum_a += time_a;
        sum_b += time_b;
        if (time_a > worst_a)
        {
            worst_a = time_a;
        }
        if (time_b > worst_b)
        {
            worst_b = time_b;
        }
        printf("%-28.28s %8d 512.4f %12.4f %8.1fx %5s\n", line, count_b, time_a * 1000.0, time_b * 1000.0, time_b > 0 ? time_a / time_b : 0.0, same ? "yes" : "NO");
        if (csv != NULL)
        {
            fprintf(csv, "\"%s\",%d, %.6f, %.6f, %.2f, %s\n", line, count_b, time_a * 1000.0, time_b * 1000.0, time_b > 0 ? time_a / time_b : 0.0, samw ? "yes" : "no");
        }
    }
    fclose(qfile);
    printf("\n==================== BENCHMARK SUMMARY ====================\n");
    printf("Documents               : %d\n", doc_count);
    printf("Terms indexed           : %ld\n", total_words);
    printf("Unique terms / postings : %ld / %ld\n", index.unique_terms, index.total_postings);
    printf("Index build time        : %.4f s\n", index.build_time);
    printf("index memory (B only    : %.2f KB\n", index.memory_bytes / 1024.0);
    if (timed > 0)
    {
        double avg_a = sum_a / timed, avg_b = sum_b / timed;
        printf("Queries timed               : %d\n", timed);
        printf("A average time per query    : %.4f ms (%.0f queries/s)\n", avg_a * 1000.0, avg_a > 0 ? 1.0 / avg_a : 0.0);
        printf("B average time per query    : %.4f ms (%.0f queries/s)\n", avg_b * 1000.0, avg_b > 0 ? 1.0 / avg_b : 0.0);
        printf("A slowest query             : %.4f ms\n", worst_a * 1000.0);
        printf("B slowest query             : %.4f ms\n", worst_b * 1000.0);
        printf("Average speed-up (A / B)    : %.1fx\n", avg_b > 0 ? avg_a / avg_b : 0.0);
        printf("Same results                : %d of %d queries\n", agree, timed);

        if (csv != NULL)
        {
            fprintf(csv, "\nsummary, documents, %d\n", doc_count);
            fprintf(csv, "summary, build_seconds, %.6f\n", index.build_time);
            fprintf(csv, "summary, index_memory_bytes, %lu\n", (unsigned long)index.memory_bytes);
            fprintf(csv, "summary, avg_A_ms, %.6f\n", avg_a * 1000.0);
            fprintf(csv, "summary, avg_B_ms, %.6f\n", avg_b * 1000.0);
            fprintf(csv, "summary, same_results, %d/%d\n", agree, timed);
        }
    }
    if (csv != NULL)
    {
        fclose(csv);
        printf("Per-query results saved to benchmark.csv\n");
    }
    free(res_a);
    free(res_b);
    index_free(&index);
    freeDocuments(collection, doc_count);
    return 0;
}
