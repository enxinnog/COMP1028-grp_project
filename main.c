#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "file_reader.h"
#include "tokenizer.h"
#include "report.h"
#include "search.h"

#define DEFAULT_TOP_K 10
#define MAX_INPUT_LINE 512

static void discard_rest_of_line(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

static int read_line(char *buf, size_t size)
{
    size_t len;

    if (fgets(buf, (int)size, stdin) == NULL) {
        return 0;
    }
    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        discard_rest_of_line();
    }
    return 1;
}

static int read_int(const char *prompt, int min_val, int max_val, int *out)
{
    char line[MAX_INPUT_LINE];
    char *endptr;
    long val;

    for (;;) {
        printf("%s", prompt);
        if (!read_line(line, sizeof(line))) {
            return 0;
        }
        errno = 0;
        val = strtol(line, &endptr, 10);
        while (*endptr == ' ' || *endptr == '\t') {
            endptr++;
        }
        if (endptr != line && *endptr == '\0' && errno == 0 &&
            val >= min_val && val <= max_val) {
            *out = (int)val;
            return 1;
        }
        printf("Invalid input. Enter a number between %d and %d.\n",
               min_val, max_val);
    }
}

static void print_menu(int doc_count, int normalized, int top_k)
{
    printf("\n==================== Document Search Menu ====================\n");
    printf("Loaded documents: %d | Normalised: %s | Top-K: %d\n",
           doc_count, normalized ? "YES" : "NO", top_k);
    printf("--------------------------------------------------------------\n");
    printf("1. Load document folder\n");
    printf("2. Normalise loaded documents\n");
    printf("3. View collection statistics\n");
    printf("4. View a document by ID\n");
    printf("5. Search documents\n");
    printf("6. Save last search results to report.txt\n");
    printf("7. Set Top-K results (%d)\n", top_k);
    printf("0. Exit\n");
    printf("==============================================================\n");
}

int main(void)
{
    static Document collection[MAX_DOCS];
    int doc_count = 0;
    int normalized = 0;
    int top_k = DEFAULT_TOP_K;
    int choice;
    SearchResults last_results;

    search_results_init(&last_results);
    load_stopwords("stopwords.txt");

    for (;;) {
        print_menu(doc_count, normalized, top_k);
        if (!read_int("Select an option (0-7): ", 0, 7, &choice)) {
            printf("\nEnd of input. Exiting.\n");
            break;
        }

        if (choice == 0) {
            break;
        } else if (choice == 1) {
            char folder[MAX_PATH_LEN];
            int i;

            printf("Enter folder path: ");
            if (!read_line(folder, sizeof(folder))) {
                break;
            }
            if (folder[0] == '\0') {
                printf("Folder path cannot be empty.\n");
                continue;
            }

            if (doc_count > 0) {
                freeDocuments(collection, doc_count);
                doc_count = 0;
                normalized = 0;
                search_results_free(&last_results);
            }

            doc_count = loadDirectory(folder, collection, MAX_DOCS);
            for (i = 0; i < doc_count; i++) {
                normalizeDocument(&collection[i]);
            }
            normalized = (doc_count > 0) ? 1 : 0;
        } else if (choice == 2) {
            int i;

            if (doc_count <= 0) {
                printf("No documents loaded. Load a folder first (Option 1).\n");
                continue;
            }
            if (normalized) {
                printf("Documents are already normalised.\n");
                continue;
            }
            for (i = 0; i < doc_count; i++) {
                normalizeDocument(&collection[i]);
            }
            normalized = 1;
            printf("Normalised %d document(s).\n", doc_count);
        } else if (choice == 3) {
            if (doc_count <= 0) {
                printf("No documents loaded. Load a folder first (Option 1).\n");
                continue;
            }
            printCollectionStats(collection, doc_count);
        } else if (choice == 4) {
            int doc_id;
            Document *doc;

            if (doc_count <= 0) {
                printf("No documents loaded. Load a folder first (Option 1).\n");
                continue;
            }
            if (!read_int("Enter document ID: ", 1, doc_count, &doc_id)) {
                break;
            }
            doc = findDocumentById(collection, doc_count, doc_id);
            if (doc == NULL) {
                printf("Document ID %d not found.\n", doc_id);
            } else {
                viewDocument(doc->filepath);
            }
        } else if (choice == 5) {
            char query_text[MAX_QUERY_LEN];
            Query q;

            if (doc_count <= 0) {
                printf("No documents loaded. Load a folder first (Option 1).\n");
                continue;
            }
            if (!normalized) {
                int i;
                for (i = 0; i < doc_count; i++) {
                    normalizeDocument(&collection[i]);
                }
                normalized = 1;
            }

            printf("Enter search query: ");
            if (!read_line(query_text, sizeof(query_text))) {
                break;
            }
            query_parse(query_text, &q);
            if (q.term_count == 0) {
                if (q.stopwords_removed > 0) {
                    printf("Query contained only stopwords (%ld removed).\n",
                           q.stopwords_removed);
                } else {
                    printf("Query contained no searchable terms.\n");
                }
                continue;
            }

            if (!search_documents(collection, doc_count, &q, &last_results)) {
                printf("Error: Search failed due to memory allocation.\n");
                continue;
            }
            search_print(stdout, &last_results, collection, doc_count, top_k);
        } else if (choice == 6) {
            FILE *fp;

            if (!last_results.valid) {
                printf("No search results available yet. Run a search first (Option 5).\n");
                continue;
            }
            fp = fopen("report.txt", "w");
            if (fp == NULL) {
                printf("Error: Could not open 'report.txt' for writing.\n");
                continue;
            }
            search_print(fp, &last_results, collection, doc_count, top_k);
            fclose(fp);
            printf("Saved search results to 'report.txt'.\n");
        } else if (choice == 7) {
            int new_k;
            if (!read_int("Enter new Top-K (1-100): ", 1, 100, &new_k)) {
                break;
            }
            top_k = new_k;
            printf("Top-K updated to %d.\n", top_k);
        }
    }

    search_results_free(&last_results);
    if (doc_count > 0) {
        freeDocuments(collection, doc_count);
    }
    return 0;
}
