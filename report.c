#include "report.h"
#include <stdio.h>

void printCollectionStats(Document collection[],int doc_count){
    long total_terms=0;
    int empty_docs=0;
    int cut_docs=0;
    int largest=0;
    int smallest=0;
    int i;

    if (doc_count<=0){
        printf("No documents loaded.\n");
        return;
    }

    for (i=0;i<doc_count;i++){
        total_terms+=collection[i].word_count;
        if(collection[i].word_count==0){
            empty_docs++;
        }
        if(collection[i].word_count>=MAX_WORDS){
            cut_docs++;
        }
        if(collection[i].word_count>collection[largest].word_count){
            largest=i;
        }
        if(collection[i].word_count<collection[smallest].word_count){
            smallest=i;
        }
    }
    printf("\n======================Collection Statistics======================\n");
    printf("%-22s %d\n","Documents:",doc_count);
    printf("%-22s %d\n","Empty documents:",empty_docs);
    printf("%-22s %d\n","Cut at MAX_WORDS:",cut_docs);
    printf("%-22s %ld\n","Total terms:",total_terms);
    printf("%-22s %.1f\n","Average terms/doc:",(double)total_terms/doc_count);
    printf("%-22s %s (%d terms)\n","Largest document:",collection[largest].filename,collection[largest].word_count);
    printf("%-22s %s (%d terms)\n","Smallest document:",collection[smallest].filename,collection[smallest].word_count);
    printf("==================================================================\n");
}