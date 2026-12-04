#include <stdio.h>
#include<time.h>
#include"file_reader.h"
#include"inverted_index.h"
#include"search.h"

#define REPEATS 1000 //run each query this many times, then average

static Document collection[MAX_DOCS];

static const char *folders[]={"bench_docs/docs100", "bench_docs/docs300", "bench_docs/docs600"};
#define NUM_FOLDERS 3

static const char *queries[]={
    "space",
    "space shuttle",
    "space shuttle launch orbit",
    "car",
    "car engine", 
    "car engine oil price", 
    "quantumbanana"
};
#define NUM_QUERIES 7

int main(void){
    FILE *csv;
    int f,i,r;

    if(load_stopwords("stopwords.txt")==0){
        printf("Warning: no stopwords loaded.\n");
    }
    csv=fopen("benchmark_results.csv","w");
    if(csv==NULL){
        printf("Error: cannot create benchmark_results.csv\n");
        return 1;
    }
    fprintf(csv,"folder, documents, unqiue_terms, postings, build_s, query, terms, matches, avg_ms\n");
    for(f=0; f<NUM_FOLDERS; f++){
        InvertedIndex index;
        int n=loadDirectory(folders[f], collection, MAX_DOCS);
        if(n==0){
            printf("Error: no documents loaded from %s\n", folders[f]);
            continue;
        }
        //build index: cleans every doc with normalizeDocument()
        index_init(&index);
        if(!index_build(&index, collection, n)){
            freeDocuments(collection,n);
            continue;
        }
        printf("\n===== %s: %d documents =====\n",folders[f],n);
        printf("Index build: %.3f s | unique terms %ld | postings %ld | memory %.1fKB\n",index.build_time, index.unique_terms, index.total_postings, index.memory_bytes/1024.0);
        printf("%-30s %-6s %-8s %s\n", "Query","Terms","Matches", "Avg time(ms)");
        for (i=0; i<NUM_QUERIES; i++){
            Query q;
            SearchResults res;
            clock_t start;
            double avg_ms;

            query_parse(queries[i],&q);
            search_results_init(&res);

            start=clock();
            for(r=0; r<REPEATS; r++){
                search_documents(collection,n,&q,&res);
            }
            avg_ms=(double)(clock()-start)/CLOCKS_PER_SEC * 1000.0/REPEATS;
            printf("%-30s %-6d %-8d %.4f\n",queries[i],q.term_count,res.count,avg_ms);
            fprintf(csv,"%s,%d,%ld,%ld,%.4f,%s,%d,%d,%.4f\n",folders[f],n,index.unique_terms, index.total_postings, index.build_time, queries[i], q.term_count, res.count, avg_ms);
            search_results_free(&res);
        }
        index_free(&index);
        freeDocuments(collection,n);
    }
    fclose(csv);
    printf("\nResults saved to benchmark_results.csv\n");
    return 0;
}

