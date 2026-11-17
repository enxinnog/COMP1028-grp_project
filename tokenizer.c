#include "tokenizer.h" /*some is from file_reader.h*/
#include <stdio.h>
#include <string.h>
#include <ctype.h> /*isalpha,tolower*/
#include <stdlib.h>

#define MAX_STOPWORDS 500

static char stopwords[MAX_STOPWORDS][MAX_WORD_LEN]; /* the list          */
static int stopword_count = 0;                      /* how many loaded   */

/*compare 2 words alphabetically. use qsort, bsearch*/
static int compare_words(const void *a, const void *b)
{
    return strcmp((const char *)a, (const char *)b);
}

/*read stopword file into a list and sort it
  return how many stopwords were loaded*/
int load_stopwords(const char *path)
{
    FILE *file = fopen(path, "r");
    if (file == NULL)
    {
        printf("Warning: cannot open stopword file '%s'. No stopwords will be removed.\n", path);
        return 0;
    }

    stopword_count = 0;
    char word[MAX_WORD_LEN];
    while (stopword_count < MAX_STOPWORDS && fscanf(file, "%49s", word) == 1)
    {
        to_lowercase(word);
        strcpy(stopwords[stopword_count], word);
        stopword_count++;
    }
    fclose(file);

    qsort(stopwords, stopword_count, MAX_WORD_LEN, compare_words);
    return stopword_count;
}

/*check if a word is stopword using binary search
  yes=1, no=0*/
int is_stopword(const char *word)
{
    return bsearch(word, stopwords, stopword_count, MAX_WORD_LEN, compare_words) != NULL;
}


/*change every letter in sting to lowercase*/
void to_lowercase(char *s)
{
    for (int i = 0; s[i] != '\0'; i++)
    {
        s[i] = tolower((unsigned char)s[i]);
    }
}

/*split text into lowercase, dropping symbols, digits n words<2letters. apostrophes r removed. returns amt of words found*/
int tokenize(const char *text, char tokens[][MAX_WORD_LEN], int max_tokens)
{
    int count = 0;              /* how many tokens saved so far      */
    char current[MAX_WORD_LEN]; /* the word currently being built     */
    int len = 0;
    if (text == NULL)
    {
        return 0;
    }
    for (int i = 0;; i++)
    {
        char c = text[i];
        if (isalpha((unsigned char)c))
        {
            if (len < MAX_WORD_LEN - 1)
            { /* leave room for '\0' */
                current[len] = tolower((unsigned char)c);
                len++;
            }
        }
        else if (c == '\'')
        {
            /* apostrophe: skip it, so "don't" becomes "dont" */
        }
        else
        {
            if (len >= MIN_TOKEN_LEN && count < max_tokens)
            {                                   /*at least 2 letters needed*/
                current[len] = '\0';            /* finish the string  */
                strcpy(tokens[count], current); /* save it            */
                count++;
            }
            len = 0; /* start a new word   */
            if (c == '\0')
                break; /* end of text: stop  */
        }
    }
    return count;
}

/*clean all words: spilt, lowercase, remove stopwords. then save them back into it*/
void normalizeDocument(Document *doc)
{
    /* use separate arrays, so spiltting words doesnt overwrite unread words*/
    char (*clean)[MAX_WORD_LEN] = malloc(MAX_WORDS * sizeof *clean);
    if (clean == NULL)
    {
        printf("Error: out of memory in normalizeDocument.\n");
        return;
    }

    int clean_count = 0;
    char tokens[MAX_WORD_LEN][MAX_WORD_LEN]; /* tokens from ONE raw word */

    for (int i = 0; i < doc->word_count; i++)
    {
        int n = tokenize(doc->words[i], tokens, MAX_WORD_LEN);

        for (int j = 0; j < n; j++)
        {
            if (is_stopword(tokens[j]))
                continue; /* drop stopwords   */
            if (clean_count >= MAX_WORDS)
                break; /* array is full    */
            strcpy(clean[clean_count], tokens[j]);
            clean_count++;
        }
    }

    /* Copy the clean words back into the document */
    for (int i = 0; i < clean_count; i++)
    {
        strcpy(doc->words[i], clean[i]);
    }
    doc->word_count = clean_count;

    free(clean); /* always free what you malloc */
}