//unit tests for tokenizer.c 
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "tokenizer.h"

static int passed=0, failed=0;

//tokenize one input and compare with the expected words; prints PASS or FAIL
static void check(const char *input, int expected_count, const char *expected[])
{
    char tokens[20][MAX_WORD_LEN]; //at most 20 result words
    int n=tokenize(input, tokens, 20);
    int ok=(n==expected_count);
    for (int i=0; ok && i<n; i++){
        if (strcmp(tokens[i], expected[i])!=0)ok=0;
    }
    printf("%s  \"%s\"-> %d token(s):", ok ? "PASS":"FAIL", input, n);
    for (int i=0; i<n; i++){
        printf("[%s]", tokens[i]);
    }
    printf("\n");
    ok? passed++ : failed++;
}

int main(void){
    /*stopword list*/
    int sw=load_stopwords("stopwords.txt");
    printf("Loaded %d stopwords\n",sw);
    printf("is_stopword(\"the\")=%d (expect 1)\n", is_stopword("the"));
    printf("is_stopword(\"energy\")=%d (expect 0)\n\n", is_stopword("energy"));

    /*to_lowercase*/
    char s[]="HeLLo WORLD";
    to_lowercase(s);
    printf("to_lowercase -> \"%s\" (expect \"hello world\")\n\n",s);

    /*tokenize: expected words follow the tokenizer rules*/
    const char *e1[]={"hello","world"};
    check("Hello World!",2,e1);
    const char *e2[]={"renewable","energy"};
    check("renewable-energy",2,e2);
    check("",0,NULL);
    check("!!! @@@ ###",0,NULL);
    const char *e3[]={"energy","energy"};
    check("energy    energy",2,e3);
    const char *e4[]={"ro","gram","ing"};
    check("P@RO#$GRAM**M()ing",3,e4);
    const char *e5[]={"apples"};
    check("1234apples456",1,e5);
    const char *e6[]={"dont"};
    check("Don't",1,e6);
    check("a b c",0,NULL);
    check(NULL,0,NULL);

    /*normalizeQuery: same rule + stopwords + duplicates rmved*/
    char terms[20][MAX_WORD_LEN];
    int q=normalizeQuery("The Renewable ENERGY energy!!", terms,20);
    int q_ok=(q == 2&& strcmp(terms[0], "renewable")==0 && strcmp(terms[1],"energy")==0);
    printf("%s query \"The Renewable ENERGY energy!!\"->%d term(s):",q_ok ? "PASS" : "FAIL",q);
    for (int t=0; t<q; t++){
        printf("[%s]", terms[t]);
    }
    printf("\n");
    q_ok ? passed++ : failed++;

    int q2=normalizeQuery("the and a", terms,20);
    printf("%s query \"the and a\" -> %d term(s) (expect 0)\n",q2==0 ? "PASS" : "FAIL",q2);
    q2==0? passed++:failed++;
    
    //normalizeDocument on a real file (dummy.txt)
    static Document doc;
    processDocument("test_docs/dummy.txt",&doc);
    printf("\nBefore normalise: %d words\n", doc.word_count);
    normalizeDocument(&doc);
    printf("After normalise: %d words\n", doc.word_count);
    for(int i=0; i<doc.word_count; i++){
        printf("  [%s]\n",doc.words[i]);
    }
    free(doc.words);
    printf("\n%d passed, %d failed\n", passed, failed);
    return failed? 1:0;
}   