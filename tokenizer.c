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

/*check if a word is stopword using bsearch
  yes=1, no=0*/
int is_stopword(const char *word)
{
    return bsearch(word, stopwords, stopword_count, MAX_WORD_LEN, compare_words) != NULL;
}


/*change every letter in string to lowercase*/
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
            /* skip apostrophe*/
        }
        else
        {
            if (len >= MIN_TOKEN_LEN && count < max_tokens)
            {                                   /*at least 2 letters needed*/
                current[len] = '\0';            
                strcpy(tokens[count], current); 
                count++;
            }
            len = 0; 
            if (c == '\0')
                break; 
        }
    }
    return count;
}

/*clean all words: split, lowercase, remove stopwords. then save them back into it*/
void normalizeDocument(Document *doc)
{
    /*temporary space for word split*/
    char (*clean)[MAX_WORD_LEN] = malloc(MAX_WORDS * sizeof *clean);
    if (clean == NULL)
    {
        printf("Error: out of memory in normalizeDocument.\n");
        return;
    }

    int clean_count = 0;
    char tokens[MAX_WORD_LEN][MAX_WORD_LEN]; 

    for (int i = 0; i < doc->word_count; i++){ //every raw word
        int n = tokenize(doc->words[i], tokens, MAX_WORD_LEN); //split

        for (int j = 0; j < n; j++) //every piece
        {
            if (is_stopword(tokens[j])) //skip stopword
                continue; 
            if (clean_count >= MAX_WORDS) //stop if array is full
                break; 
            strcpy(clean[clean_count], tokens[j]); //keep
            clean_count++;
        }
    }

    /* Copy the clean words back into the document */
    for (int i = 0; i < clean_count; i++)
    {
        strcpy(doc->words[i], clean[i]);
    }
    doc->word_count = clean_count; //update word count

    free(clean); 
}

/*clean search query*/
int normalizeQuery(const char *query, char terms[][MAX_WORD_LEN], int max_terms){
    char tokens[MAX_QUERY_TOKENS][MAX_WORD_LEN]; //max 256 words bfr stopwords/repeats
    int n=tokenize(query, tokens, MAX_QUERY_TOKENS); //tokenize
    int count=0; //word count

    for (int i=0; i<n && count<max_terms; i++){
        if (is_stopword(tokens[i])) {
            continue;  //skip stopwords
        }
        int duplicate=0; //check if repeat
        for (int j=0; j<count; j++){
            if(strcmp(terms[j], tokens[i])==0){
                duplicate=1;
                break; //if repeat, stop checking&skip
            }
        }
    
        if(!duplicate){
            strcpy(terms[count], tokens[i]);
            count++;
        }
    }
    return count;
}

