//stage 1 test: run tokenizer over every file in a folder
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <dirent.h>
#include"tokenizer.h"

//compare 2 words, for qsort
static int cmp_words(const void *a, const void *b){
    return strcmp((const char *)a, (const char *)b);
}

//count distinct words in a list (sorts the list given)
static long count_unique(char(*words)[MAX_WORD_LEN], long n){
    if(n==0){
        return 0;
    }
    qsort(words,n,MAX_WORD_LEN,cmp_words);
    long unique=1;
    for (long i=1; i<n; i++){
        if (strcmp(words[i],words[i-1])!=0){
            unique++;
        }
    }
    return unique;
}

//load every file in the folder, clean it, print raw vs clean word counts and unique terms
int main(int argc, char *argv[]){
    const char *folder = (argc>1)? argv[1]:"newsgroups";
    if(load_stopwords("stopwords.txt")==0){
        printf("Warning: no stopwords loaded.\n");
    }
    DIR *dir=opendir(folder);
    if(dir==NULL){
        printf("Error: cannot open folder '%s'\n",folder);
        return 1;
    }

    FILE *csv = fopen("stage1_results.csv","w");
    if(csv==NULL){
        printf("Error: cannot create stage1_results.csv\n");
        closedir(dir);
        return 1;
    }
    fprintf(csv,"file,raw_words,clean_words,unique_terms,hit_5000_limit\n");

    static Document doc;
    char (*all)[MAX_WORD_LEN]=NULL;
    long all_count=0, all_cap=0;

    int docs=0, empty_docs=0, truncated=0;
    long total_raw=0, total_clean=0;
    clock_t start = clock();

    struct dirent *entry;
    while((entry=readdir(dir))!=NULL){
        if(entry->d_name[0]=='.'){
            continue;
        }
        char path[512];
        snprintf(path,sizeof path,"%s/%s",folder,entry->d_name);
        if(processDocument(path,&doc)==DOC_UNREADABLE){
            continue;
        }
        int raw=doc.word_count;
        if(doc.was_cut){
            truncated++;
        }
        normalizeDocument(&doc);
        int clean=doc.word_count;
        if(clean==0){
            empty_docs++;
        }
        //unique terms in this doc (sort a copy)
        char (*copy)[MAX_WORD_LEN]=malloc((clean>0? clean:1)* sizeof *copy);
        if(copy==NULL){
            printf("Out of memory\n");
            break;
        }
        if (clean>0){
            memcpy(copy,doc.words,clean * sizeof *copy);
        }
        long unique=count_unique(copy,clean);
        free (copy);

        //keep every clean word for collection-wide unique count
        if(all_count+clean>all_cap){
            long new_cap = (all_cap==0)? 100000:all_cap*2;
            while(new_cap<all_count+clean){
                new_cap *=2;
            }
            void *tmp=realloc(all,new_cap * sizeof *all);
            if(tmp==NULL){
                printf("Out of memory\n");
                break;
            }
            all=tmp;
            all_cap=new_cap;
        }
        if(clean>0){
            memcpy(all[all_count],doc.words, clean * sizeof *all);
        }
        all_count += clean;

        fprintf(csv, "%s,%d,%d,%ld,%s\n",entry->d_name,raw,clean,unique,doc.was_cut? "yes":"no");
        docs++;
        total_raw+=raw;
        total_clean+=clean;
        free(doc.words);
        doc.words=NULL;
    }
    double seconds=(double)(clock()-start)/CLOCKS_PER_SEC;
    closedir(dir);
    fclose(csv);

    long collection_unique=count_unique(all,all_count);
    free(all);

    printf("\n==== Stage 1 test: %s ====\n",folder);
    printf("Documents processed      : %d\n",docs);
    printf("Raw words (before)       : %ld\n",total_raw);
    printf("Clean words (after)      : %ld\n",total_clean);
    printf("Words removed            : %ld\n",total_raw-total_clean);
    printf("Unique terms (collection): %ld\n",collection_unique);
    printf("Empty after cleaning     : %d\n", empty_docs);
    printf("Hit 5000-word limit      : %d\n",truncated);
    printf("Time (load + clean)      : %.3fs\n",seconds);
    printf("Per-document results saved to stage1_results.csv\n");
    return 0;
}

