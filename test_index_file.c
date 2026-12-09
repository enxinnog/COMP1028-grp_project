#include <stdio.h>
#include <string.h>
#include "index_file.h"

static Document collection[MAX_DOCS];
static Document loaded_docs[MAX_DOCS];

static void dump_term(const IndexNode *node, void *context)
{
    FILE *out = (FILE *)context;
    const Posting *p;
    fprintf(out, "%s %d %ld:", (*node).term, (*node).doc_freq, (*node).total_freq);
    for (p = (*node).head; p != NULL; p = (*p).next)
    {
        fprintf(out, " %d:%d", (*p).doc_id, (*p).term_freq);
    }
    fprintf(out, "\n");
}
int main(void)
{
    InvertedIndex built, loaded;
    FILE *a, *b;
    int n, m, i;

    load_stopwords("stopwords.txt");
    n = loadDirectory("test_docs", collection, MAX_DOCS);
    index_init(&built);
    index_build(&built, collection, n);
    printf("Built: %ld terms, %ld postings, height %d\n", built.unique_terms, built.total_postings, index_height(&built));
    index_save(&built, collection, n, "index.txt");

    index_init(&loaded);
    m = index_load(&loaded, loaded_docs, MAX_DOCS, "index.txt");
    printf("Loaded: %ld terms, %ld postings, height %d\n", loaded.unique_terms, loaded.total_postings, index_height(&loaded));
    a = fopen("dump_built.txt", "w");
    index_traverse_inorder(&built, dump_term, a);
    fclose(a);
    b = fopen("dump_loaded.txt", "w");
    index_traverse_inorder(&loaded, dump_term, b);
    fclose(b);

    for (i = 0; i < m; i++)
    {
        printf("doc %d %-12s unique = %d path = %s\n", loaded_docs[i].doc_id, loaded_docs[i].filename, index_doc_unique_terms(&loaded, i + 1), loaded_docs[i].filepath);
    }
    index_load(&loaded, loaded_docs, MAX_DOCS, "missing.txt");
        FILE *t = fopen("truncated.txt", "w");
    if (t != NULL)
    {
        fprintf(t, "DSIR_INDEX 1\nDOCS 3\n");   /* header OK, but the document list is missing */
        fclose(t);
    }
    index_load(&loaded, loaded_docs, MAX_DOCS, "truncated.txt");
    index_load(&loaded, loaded_docs, MAX_DOCS, "stopwords.txt");

    index_free(&built);
    index_free(&loaded);
    freeDocuments(collection, n);
    freeDocuments(loaded_docs, m);
    return 0;
}