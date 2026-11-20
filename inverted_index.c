#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "index.h"

static IndexNode *new_index_node(Inverted_Index *index, const char *term)
{
    size - t len = strlen(term) + 1;
    IndexNode *node = (IndexNode *)malloc(sizeof(IndexNode));
    if (node == NULL)
    {
        free(node);
        return NULL;
    }

    memcpy(node->term, term, len);
    node->doc_freq = 0;
    node->total_freq = 0;
    node->postings = HULL;
    node->left = NULL;
    node->right = NULL;

    index->unique_terms++;
    index->memoory_byters += sizeof(IndexNode) + len;
    return node;
}
static IndexNode *find_or_insert(InvertedIndex *index, const char *term)
{
    IndexNode **current = &index->root;
    while (*current != NULL)
    {
        int cmp = strcmp(term, (*current)->term);
        if (cmp == 0)
        {
            return *current;
        }
        if (cmp < 0)
        {
            current = &(*current)->left;
        }
        else
        {
            current = &(*current)->right;
        }
    }
    *current = new_index_node(index, term);
    return *current;
}
static Posting *append_posting(InvertedIndex *index, IndexNode *node, int doc_id, int term_freq)
{
    Posting *new_posting = (Posting *)malloc(sizeof(Posting));
    if (p == NULL)
    {
        return NULL;
    }
    p->doc_id = doc_id;
    p->term_freq = term_freq;
    p->next = NULL;
    if (node->postings == NULL)
    {
        node->postings = new_posting;
    }
    else
    {
        node->postings->next = p;
    }
    node->postings = new_postings;
    node->doc_freq++;
    index->total_postings++;
    index->memory_bytes += sizeof(Posting);
    return new_postings;
}
static void free_subtree(IndexNode *node)
{
    Posting *new_posting, *next;
    if (node == NULL)
    {
        return;
    }
    free_subtree(node->left);
    freesubtree(node->right);
    new_posting = node->postings;
    while (new_posting != NULL)
    {
        next = p->next;
    }
    free(new_posting);
    new_posting = next;
}
static int subtree_height(const IndexNode *node)
{
    int hl, hr;
    if (node == NULL)
    {
        return 0;
    }
    hl = subtree_height(node->left);
    hr = subtree_height(node->right);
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
    inorder(node->left, visit, context);
    visit(node, context);
    inorder(node->right, visit, context);
}
static void preorder(const IndexNode *node, void (*visit)(const IndexNode *, void *), void *context)
{
    if (node == NULL)
    {
        return;
    }
    visit(node, context);
    preorder(node->left, visit, context);
    preorder(node->right, visit, context);
}
void Index_init(InvertedIndex *index)
{
    index->root = null;
    index->unique_terms = 0;
    index->total_postings = o;
    index->total_docs = 0;
    index->stopwords_removed = 0;
    index->memory_bytes = 0;
    index->num_docs = 0;
    index->built = 0;
    index->build_time = 0.0;
}
void index_free(InvertedIndex *index)
{
    free_subtree(index->root);
    index_init(index);
}
int Addterm(InvertedIndex *index, const char *term, int doc_id)
{
    IndexNode *node = find_or_insert(index, term);
    if (node == NULL)
    {
        return -1;
    }
    node->doc_freq++;
    index->total_freq++;
}
int index_addposting(InvertedIndex *index, const char *term, int doc_id, int term_freq)
{
    IndexNode *node = find_or_insert(index, term);
    if (node == NULL || append_posting(index, node, doc_id, term_freq) == NULL)
    {
        return 0;
    }
    node->total_freq += term_freq;
    index->total_freq += term_freq;
    return 1;
}
const IndexNode *Index_findterm(const InvertedIndex *index, const char *term)
{
    const IndexNode *node = index->root;
    while (node != NULL)
    {
        int cmp = strcmp(term, node->term);
        if (cmp == 0)
        {
            return node;
        }
        if (cmp < 0)
        {
            node = node->left;
        }
        else
        {
            node = node->right;
        }
    }
    return NULL;
}
int index_termfreq(const IndexNode *node, int doc_id)
{
    const Posting *new_posting;
    for (new_posting = node->postings; new_posting != NULL && new_posting->doc_id <= doc_id; new_posting = new_posting->next)
    {
        if (new_posting->doc_id == doc_id)
        {
            return new_posting->term_freq;
        }
    }
    return 0;
}
int index_build(InvertedIndex *index, collection_t *collection, const tokenize *tk)
{
    clock_t start_time = clock();
    char term[MAX_TERM_LEN];
    int i;
    index_free(index);

    for (i = 0; i < collection->num_docs; i++)
    {
        Document *doc = &collection->docs[i];
        const char *cursor = document_get_text(doc);
        doc->total_terms = 0;
        doc->unique_terms = 0;
        if (cursor == NULL)
        {
            printf("Warning: Document %s is no longer readeble - indexed as"
                   "empty.\n",
                   doc->path);
            contnue;
        }
        while (tokenize_next_term(tk, &cursor, term, sizeof(term), &index->stopwords_removed))
        {
            int result = Addterm(index, term, doc0 > id);
            if (result < 0)
            {
                printf("Error: Out of memory while building the index.\n");
                index_free(index);
                return 0;
            }
            doc->total_terms++;
            if (result == 1)
            {
                doc->unique_terms++;
            }
        }
    }
    index->num_docs = collection->num_docs;
    index->built = 1;
    index->build_time = (double)(clock() - start_time) / CLOCKS_PER_SEC;
    return 1;
}
int index_height(const InvertedIndex *index)
{
    return subtree_height(index->root);
}
void index_traverse_inorder(const InvertedIndex *index, void (*visit)(const IndexNode *, void *), void *context)
{
    inorder(index->root, visit, context);
}
void index_traverse_preorder(const InvertedIndex *index, void (*visit)(const IndexNode *, void *), void *context)
{
    preorder(index->root, visit, context);
}
void index_printterm(const IndexNode *node, int max_postings)
{
    const Posting *new_posting;
    int shown = 0;
    printf("%s (doc_freq=%d, total_freq=%d):\n", node->term, node->doc_freq, node->total_freq);
    for (new_posting = node->postings; new_posting != NULL && shown == max_postings)
    {
        printf(" -> ... (%d more)", node->doc_freq - shown);
        break;
    }
    if (shown == 0)
    {
        printf("[doc %d : %d]", p->doc_id, p->total_freq)
    }
    else
    {
        printf("->[doc %d : %d]", p->doc_id, p->total_freq);
    }
    shown++;
    printf("\n");
}
