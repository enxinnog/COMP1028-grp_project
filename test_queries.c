//unit tests for query cleaning (normalizeQuery): 14 edge cases
#include <stdio.h>
#include <string.h>
#include "tokenizer.h"

#define MAX_TERMS 20

static int passed=0,failed=0;

//run one query through normalizeQuery and compare with the expected terms
static void checkQuery(const char*label,const char*query,int expected_count,const char*expected[]){
    char terms[MAX_TERMS][MAX_WORD_LEN];
    int n,i,is_correct;

    n=normalizeQuery(query,terms,MAX_TERMS);
    is_correct=(n==expected_count);
    for (i=0;is_correct && i<n;i++){
        if (strcmp(terms[i],expected[i])!=0){
            is_correct=0;
        }
    }
    printf("%s %-22s \"%.30s\" -> %d term(s):",is_correct?"PASS":"FAIL",label,query?query:"(NULL)",n);
    for(i=0;i<n;i++){
        printf("[%s]",terms[i]);
    }
    printf("\n");
    if(is_correct){
        passed++;
    }else{
        failed++;
    }

}

//run the query test cases: normal, same-resultt, nothing searchable and very long queries
int main(void){
    char longq[3000]="";
    int i;
    const char*e_energy[]={"energy"};
    const char*e_renew_energy[]={"renewable","energy"};
    const char*e_banana[]={"quantumbanana"};
    const char*e_solar[]={"solar","power"};

    if(load_stopwords("stopwords.txt")==0){
        printf("Warning: no stopwords loaded - some tests will fail.\n");
    }

    printf("\n--- Normal queries ---\n");
    checkQuery("single term","energy",1,e_energy);
    checkQuery("multiple terms","renewable energy",2,e_renew_energy);
    checkQuery("no-match word","quantumbanana",1,e_banana);

    printf("\n--- Same results expected ---\n");
    checkQuery("punctuation","renewable-energy",2,e_renew_energy);
    checkQuery("repeated terms","energy energy",1,e_energy);
    checkQuery("uppercase","ENERGY",1,e_energy);
    checkQuery("mixed + stopword","The SOLAR power!",2,e_solar);

    printf("\n--- Nothing searchable (should give 0 terms) ---\n");
    checkQuery("empty query","",0,NULL);
    checkQuery("only space","        ",0,NULL);
    checkQuery("only stopwords","the and a",0,NULL);
    checkQuery("only symbols","!!! @@@ ###",0,NULL);
    checkQuery("only digits","12345",0,NULL);
    checkQuery("NULL query",NULL,0,NULL);

    printf("\n--- Very long query ---\n");
    for(i=0;i<300;i++){
        strcat(longq,"energy ");
    }
    checkQuery("300 x 'energy'",longq,1,e_energy);

    printf("\n%d passed, %d failed\n",passed,failed);
    return failed?1:0;

}