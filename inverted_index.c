#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "inverted_index.h"

static IndexNode *new_index_node(InvertedIndex *index, const char *term)
{
    size_t len = strlen(term) + 1;
    IndexNode *node = (IndexNode *)malloc(sizeof(IndexNode));
    if (node == NULL)
    {
        return NULL;
    }
    (*node).term = (char *)malloc(len);
    if ((*node).term == NULL)
    {
        free(node);
        return NULL;
    }
    memcpy((*node).term, term, len);
    (*node).doc_freq = 0;
    (*node).total_freq = 0;
    (*node).head = NULL;
    (*node).tail = NULL;
    (*node).left = NULL;
    (*node).right = NULL;

    (*index).unique_terms++;
    (*index).memory_bytes += sizeof(IndexNode) + len;
    return node;
}
static IndexNode *find_or_insert(InvertedIndex *index, const char *term)
{
    IndexNode **current = &(*index).root;
    while (*current != NULL)
    {
        int cmp = strcmp(term, (**current).term);
        if (cmp == 0)
        {
            return *current;
        }
        if (cmp < 0)
        {
            current = &(**current).left;
        }
        else
        {
            current = &(**current).right;
        }
    }
    *current = new_index_node(index, term);
    return *current;
}
static Posting *append_posting(InvertedIndex *index, IndexNode *node, int doc_id, int term_freq)
{
    Posting *new_posting = (Posting *)malloc(sizeof(Posting));
    if (new_posting == NULL)
    {
        return NULL;
    }
    (*new_posting).doc_id = doc_id;
    (*new_posting).term_freq = term_freq;
    (*new_posting).next = NULL;

    if ((*node).tail == NULL)
    {
        (*node).head = new_posting;
    }
    else
    {
        (*(*node).tail).next = new_posting;
    }
    (*node).tail = new_posting;
    (*node).doc_freq++;
    (*index).total_postings++;
    (*index).memory_bytes += sizeof(Posting);
    return new_posting;
}
static void free_subtree(IndexNode *node)
{
    Posting *current, *next;
    if (node == NULL)
    {
        return;
    }
    free_subtree((*node).left);
    free_subtree((*node).right);

    current = (*node).head;
    while (current != NULL)
    {
        next = (*current).next;
        free(current);
        current = next;
    }
    free((*node).term);
    free(node);
}
static int subtree_height(const IndexNode *node)
{
    int hl, hr;
    if (node == NULL)
    {
        return 0;
    }
    hl = subtree_height((*node).left);
    hr = subtree_height((*node).right);
    if (hl > hr)
    {
        return 1 + hl;
    }
    return 1 + hr;
}
static void inorder(const IndexNode *node, void (*visit)(const IndexNode *, void *), void *context)
{
    if (node == NULL)
    {
        return;
    }
    inorder((*node).left, visit, context);
    visit(node, context);
    inorder((*node).right, visit, context);
}
static void preorder(const IndexNode *node, void (*visit)(const IndexNode *, void *), void *context)
{
    if (node == NULL)
    {
        return;
    }
    visit(node, context);
    preorder((*node).left, visit, context);
    preorder((*node).right, visit, context);
}
void index_init(InvertedIndex *index)
{
    (*index).root = NULL;
    (*index).unique_terms = 0;
    (*index).total_postings = 0;
    (*index).total_terms = 0;
    (*index).doc_unique_terms = NULL;
    (*index).memory_bytes = 0;
    (*index).num_docs = 0;
    (*index).built = 0;
    (*index).build_time = 0.0;
}
void index_free(InvertedIndex *index)
{
    free_subtree((*index).root);
    free((*index).doc_unique_terms);
    index_init(index);
}
int index_add_term(InvertedIndex *index, const char *term, int doc_id)
{
    IndexNode *node = find_or_insert(index, term);
    if (node == NULL)
    {
        return -1;
    }
    (*node).total_freq++;
    (*index).total_terms++;

    if ((*node).tail != NULL && (*(*node).tail).doc_id == doc_id)
    {
        (*(*node).tail).term_freq++;
        return 0;
    }
    if (append_posting(index, node, doc_id, 1) == NULL)
    {
        return -1;
    }
    return 1;
}
int index_add_posting(InvertedIndex *index, const char *term, int doc_id, int term_freq)
{
    IndexNode *node = find_or_insert(index, term);
    if (node == NULL || append_posting(index, node, doc_id, term_freq) == NULL)
    {
        return 0;
    }
    (*node).total_freq += term_freq;
    (*index).total_terms += term_freq;
    return 1;
}

int index_build(InvertedIndex *index, Document collection[], int doc_count)
{
    clock_t start_time = clock();
    int i, j;

    index_free(index);

    (*index).doc_unique_terms = (int *)calloc((size_t)doc_count + 1, sizeof(int));
    if ((*index).doc_unique_terms == NULL)
    {
        printf("Error: Out of memory while building the index.\n");
        return 0;
    }
    (*index).memory_bytes += ((size_t)doc_count + 1) * sizeof(int);

    for (i = 0; i < doc_count; i++)
    {
        Document *doc = &collection[i];
        if (!(*doc).is_clean)
        {
            normalizeDocument(doc);
            (*doc).is_clean = 1;
        }
        for (j = 0; j < (*doc).word_count; j++)
        {
            int result = index_add_term(index, (*doc).words[j], (*doc).doc_id);
            if (result < 0)
            {
                printf("Error: Out of memory while building the index.\n");
                index_free(index);
                return 0;
            }
            if (result == 1)
            {
                (*index).doc_unique_terms[(*doc).doc_id]++;
            }
        }
    }
    (*index).num_docs = doc_count;
    (*index).built = 1;
    (*index).build_time = (double)(clock() - start_time) / CLOCKS_PER_SEC;
    return 1;
}

const IndexNode *index_find_term(const InvertedIndex *index, const char *term)
{
    const IndexNode *node = (*index).root;
    while (node != NULL)
    {
        int cmp = strcmp(term, (*node).term);
        if (cmp == 0)
        {
            return node;
        }
        if (cmp < 0)
        {
            node = (*node).left;
        }
        else
        {
            node = (*node).right;
        }
    }
    return NULL;
}
int index_term_freq(const IndexNode *node, int doc_id)
{
    const Posting *current;
    for (current = (*node).head; current != NULL && (*current).doc_id <= doc_id; current = (*current).next)
    {
        if ((*current).doc_id == doc_id)
        {
            return (*current).term_freq;
        }
    }
    return 0;
}

int index_doc_unique_terms(const InvertedIndex *index, int doc_id)
{
    if ((*index).doc_unique_terms == NULL || doc_id < 1 || doc_id > (*index).num_docs)
    {
        return 0;
    }
    return (*index).doc_unique_terms[doc_id];
}
int index_height(const InvertedIndex *index)
{
    return subtree_height((*index).root);
}

void index_traverse_inorder(const InvertedIndex *index, void (*visit)(const IndexNode *, void *), void *context)
{
    inorder((*index).root, visit, context);
}

void index_traverse_preorder(const InvertedIndex *index, void (*visit)(const IndexNode *, void *), void *context)
{
    preorder((*index).root, visit, context);
}
void index_print_term(const IndexNode *node, int max_postings)
{
    const Posting *current;
    int shown = 0;

    printf("%s(doc_freq=%d, total_freq=%ld):", (*node).term, (*node).doc_freq, (*node).total_freq);
    for (current = (*node).head; current != NULL; current = (*current).next)
    {
        if (max_postings > 0 && shown == max_postings)
        {
            printf(" -> ... (%d more)", (*node).doc_freq - shown);
            break;
        }
        if (shown == 0)
        {
            printf("[doc %d : %d]", (*current).doc_id, (*current).term_freq);
        }
        else
        {
            printf(" -> [doc %d : %d]", (*current).doc_id, (*current).term_freq);
        }
        shown++;
    }
    printf("\n");
}