#include "report.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//compares two words alphabetically
static int compareWords(const void*a, const void*b){
    return strcmp((const char*)a,(const char*)b);
}

void printCollectionStats(Document collection[],int doc_count){
    long total_terms=0;
    int empty_docs=0;
    int cut_docs=0; //document that hit the MAX_WORDS limit
    int largest=0;  //index of the biggest document so far
    int smallest=0; //index of the smallest document so far
    int i;

    if (doc_count<=0){
        printf("No documents loaded.\n");
        return;
    }

    //one loop over all documents: add up, count, and track max/min
    for (i=0;i<doc_count;i++){
        total_terms+=collection[i].word_count;
        if(collection[i].word_count==0){
            empty_docs++;
        }
        //a document at MAX_WORDS was cut off when loading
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
    printf("%-22s %ld\n","Unique terms:",countCollectionUniqueTerms(collection,doc_count));
    printf("%-22s %.1f\n","Average terms/doc:",(double)total_terms/doc_count);
    printf("%-22s %s (%d terms)\n","Largest document:",collection[largest].filename,collection[largest].word_count);
    printf("%-22s %s (%d terms)\n","Smallest document:",collection[smallest].filename,collection[smallest].word_count);
    printf("===============================================================\n");
}

//count how many different words a document has
//copy the word, sort the copy then count how often a word differs from the one before it
int countUniqueTerms(const Document*doc){
    char (*copy)[MAX_WORD_LEN];
    int unique;
    int i;

    if (doc->word_count==0){
        return 0;
    }

    //work on a copy, so the document's own word order is not changed
    copy=malloc((size_t)doc->word_count*sizeof*copy);
    if(copy==NULL){
        return -1;
    }
    memcpy(copy, doc->words,(size_t)doc->word_count*sizeof*copy);
    qsort(copy,(size_t)doc->word_count,sizeof*copy,compareWords);   

    unique=1;   //first word is always new
    for(i=1;i<doc->word_count;i++){
        if (strcmp(copy[i],copy[i-1])!=0){
            unique++;   //different from the previous word
        }
    }
    free(copy);
    return unique;
}

//print one row per document
//shows at most max_rows rows so big collections don't flood the console;
//the full table goes to report.csv.
void printDocumentStats(Document collection[],int doc_count,int max_rows){
    int i;
    int rows;

    if (doc_count<=0){
        printf("No documents loaded.\n");
        return;
    }
    rows=(doc_count<max_rows)?doc_count:max_rows;

    printf("\n%-5s %-30s %8s %8s %8s\n","ID","File","Terms","Unique","Bytes");
    printf("---------------------------------------------------------------\n");
    for(i=0;i<rows;i++){
        printf("%-5d %-30.30s %8d %8d %8ld\n",collection[i].doc_id,collection[i].filename,collection[i].word_count,countUniqueTerms(&collection[i]),collection[i].file_size);
    }
    if (doc_count>rows){
        printf("... %d more document(s) not shown.\n",doc_count-rows);
    }
}

//print the statistics of a single document
void printOneDocumentStats(const Document*doc){
    if (doc==NULL){
        printf("Invalid document ID.\n");
        return;
    }
    printf("\n================ Document %d ================\n",doc->doc_id);
    printf("%-15s %s\n","File:", doc->filename);
    printf("%-15s %d\n","Terms:", doc->word_count);
    printf("%-15s %d\n","Unique terms:", countUniqueTerms(doc));
    printf("%-15s %ld bytes\n","Size:", doc->file_size);
    printf("=============================================\n");
}

long countCollectionUniqueTerms(Document collection[],int doc_count){
    char (*all)[MAX_WORD_LEN];
    long total=0;
    long pos=0; //where the next document's words go in the big list
    long unique;
    long i;
    int d;

    //how many words in total? (to know how much memory we need)
    for(d=0;d<doc_count;d++){
        total+=collection[d].word_count;
    }
    if (total==0){
        return 0;
    }

    //one big list for every word in the collection
    all=malloc((size_t)total*sizeof*all);
    if(all==NULL){
        return -1;
    }
    for (d=0;d<doc_count;d++){
        memcpy(all[pos],collection[d].words,(size_t)collection[d].word_count*sizeof*all);
        pos+=collection[d].word_count;
    }

    //sort, then count where the word changes
    qsort(all,(size_t)total,sizeof*all,compareWords);
    unique=1;
    for(i=1;i<total;i++){
        if (strcmp(all[i],all[i-1])!=0){
            unique++;
        }
    }
    free(all);
    return unique;
}