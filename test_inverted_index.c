#include <stdio.h>
#include "inverted_index.h"

static Document collection[MAX_DOCS];

int main(void)
{
    InvertedIndex index;
    const char *words[] = {"energy", "solar", "renewable", "geothermal", "the"};
    int n, i;

    load_stopwords("stopwords.txt");
    n = loadDirectory("test_docs", collection, MAX_DOCS);

    index_init(&index);
    if (!index_build(&index, collection, n))
    {
        return 1;
    }

    printf("\nDocs %d | unique terms %ld | postings %ld | terms %ld | height %d\n\n", index.num_docs, index.unique_terms, index.total_postings, index.total_terms, index_height(&index));
    printf("Index build time: %.4f seconds\n", index.build_time);
    printf("Index memory : %lu bytes (%.2f KB)\n\n", (unsigned long)index.memory_bytes, index.memory_bytes / 1024.0);
    for (i = 0; i < 5; i++)
    {
        const IndexNode *node = index_find_term(&index, words[i]);
        if (node != NULL)
        {
            index_print_term(node, 0);
        }
        else
        {
            printf("%s: is not in index\n", words[i]);
        }
    }
    for (i = 1; i <= n; i++)
    {
        printf("doc %d %-12s terms = %d unique = %d\n", i, collection[i - 1].filename, collection[i - 1].word_count, index_doc_unique_terms(&index, i));
    }
    index_free(&index);
    freeDocuments(collection, n);
    return 0;
}