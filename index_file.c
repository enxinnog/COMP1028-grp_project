#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "index_file.h"
#define INDEX_FILE_VERSION 1

static void save_term(const IndexNode *node, void *context)
{
    FILE *file = (FILE *)context;
    const Posting *current;

    fprintf(file, "%s %d", (*node).term, (*node).doc_freq);
    for (current = (*node).head; current != NULL; current = (*current).next)
    {
        fprintf(file, " %d:%d", (*current).doc_id, (*current).term_freq);
    }
    fprintf(file, "\n");
}
int index_save(const InvertedIndex *index, const Document collection[], int doc_count, const char *path)
{
    FILE *file;
    int i;

    if (!(*index).built)
    {
        printf("Error: Build the index before saving it.\n");
        return 0;
    }
    file = fopen(path, "w");
    if (file == NULL)
    {
        printf("Error: Cannot create index file '%s'.\n", path);
        return 0;
    }
    fprintf(file, "DSIR_INDEX %d\n", INDEX_FILE_VERSION);
    fprintf(file, "DOCS %d\n", doc_count);
    for (i = 0; i < doc_count; i++)
    {
        fprintf(file, "%d\t%d\t%d\t%d\t%s\t%s\n", collection[i].doc_id, collection[i].word_count, index_doc_unique_terms(index, collection[i].doc_id), collection[i].status, collection[i].filename, collection[i].filepath);
    }
    fprintf(file, "TERMS %ld %ld\n", (*index).unique_terms, (*index).total_postings);
    index_traverse_preorder(index, save_term, file);
    fprintf(file, "END\n");

    if (ferror(file))
    {
        fclose(file);
        printf("Error: Writing '%s' failed.\n", path);
        return 0;
    }
    fclose(file);
    printf("Index saved to '%s'.\n", path);
    return 1;
}
static char *read_field(char *start, char *dest, size_t size)
{
    char *tab = strchr(start, '\t');
    size_t len;

    if (tab == NULL)
    {
        len = strcspn(start, "\r\n");
    }
    else
    {
        len = (size_t)(tab - start);
    }
    if (len >= size)
    {
        len = size - 1;
    }
    memcpy(dest, start, len);
    dest[len] = '\0';
    return (tab == NULL) ? NULL : tab + 1;
}
static int load_failed(FILE *file, InvertedIndex *index, const char *why)
{
    printf("Error: Cannot load index file: %s\n", why);
    fclose(file);
    index_free(index);
    return -1;
}
int index_load(InvertedIndex *index, Document collection[], int max_docs, const char *path)
{
    FILE *file;
    char line[MAX_PATH_LEN + MAX_FILENAME_LEN + 64];
    char word[MAX_WORD_LEN];
    int version, doc_count, i, k;
    long n_terms, n_postings, t;
    clock_t start_time = clock();

    file = fopen(path, "r");
    if (file == NULL)
    {
        printf("Error: Cannot open index file '%s'.\n", path);
        return -1;
    }
    index_free(index);
    if (fscanf(file, "%49s %d", word, &version) != 2 || strcmp(word, "DSIR_INDEX") != 0 || version != INDEX_FILE_VERSION)
    {
        return load_failed(file, index, "not an index file (bad header)");
    }
    if (fscanf(file, "%49s %d", word, &doc_count) != 2 || strcmp(word, "DOCS") != 0 || doc_count < 0 || doc_count > max_docs)
    {
        return load_failed(file, index, "bad document count.");
    }
    if (fgets(line, sizeof(line), file) == NULL)
    {
        return load_failed(file, index, "file ends after DOCS line");
    }

    (*index).doc_unique_terms = (int *)calloc((size_t)doc_count + 1, sizeof(int));
    if ((*index).doc_unique_terms == NULL)
    {
        return load_failed(file, index, "out of memory");
    }
    (*index).memory_bytes += ((size_t)doc_count + 1) * sizeof(int);
    (*index).num_docs = doc_count;
    for (i = 0; i < doc_count; i++)
    {
        Document *doc = &collection[i];
        int id, terms, unique, status;
        char *rest;

        if (fgets(line, sizeof(line), file) == NULL || sscanf(line, "%d\t%d\t%d\t%d", &id, &terms, &unique, &status) != 4 || id != i + 1)
        {
            return load_failed(file, index, "document list is damaged");
        }
        rest = line;
        for (k = 0; k < 4 && rest != NULL; k++)
        {
            rest = strchr(rest, '\t');
            if (rest != NULL)
            {
                rest++;
            }
        }
        if (rest == NULL)
        {
            return load_failed(file, index, "document list is damaged");
        }
        rest = read_field(rest, (*doc).filename, sizeof((*doc).filename));
        if (rest == NULL)
        {
            return load_failed(file, index, "document list is damaged");
        }
        read_field(rest, (*doc).filepath, sizeof((*doc).filepath));
        (*doc).doc_id = id;
        (*doc).words = NULL;
        (*doc).word_count = terms;
        (*doc).truncated_words = 0;
        (*doc).file_size = 0;
        (*doc).was_cut = 0;
        (*doc).is_clean = 1;
        (*doc).status = status;
        (*index).doc_unique_terms[id] = unique;
    }
    if (fscanf(file, "%49s %ld %ld", word, &n_terms, &n_postings) != 3 || strcmp(word, "TERMS") != 0 || n_terms < 0)
    {
        return load_failed(file, index, "TERMS line is damaged.");
    }
    for (t = 0; t < n_terms; t++)
    {
        int doc_freq, doc_id, freq, previous = 0;

        if (fscanf(file, "%49s %d", word, &doc_freq) != 2 || doc_freq < 1)
        {
            return load_failed(file, index, "term line is damaged.");
        }
        for (k = 0; k < doc_freq; k++)
        {
            if (fscanf(file, "%d:%d", &doc_id, &freq) != 2 || doc_id <= previous || doc_id > doc_count || freq < 1)
            {
                return load_failed(file, index, "posting list is damaged.");
            }
            if (!index_add_posting(index, word, doc_id, freq))
            {
                return load_failed(file, index, "out of memory.");
            }
            previous = doc_id;
        }
    }
    if (fscanf(file, "%49s", word) != 1 || strcmp(word, "END") != 0 || (*index).unique_terms != n_terms || (*index).total_postings != n_postings)
    {
        return load_failed(file, index, "file is incomplete");
    }
    fclose(file);
    (*index).built = 1;
    (*index).build_time = (double)(clock() - start_time) / CLOCKS_PER_SEC;
    printf("Index loaded from '%s' : %d documents, %ld terms (%.4f s).\n", path, doc_count, (*index).unique_terms, (*index).build_time);
    return doc_count;
}