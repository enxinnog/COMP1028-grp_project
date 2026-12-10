/*Experiment A (linear search) vs Experiment B (index search)
   Usage:
   .\benchmark -> newsgroups subsets (100/300/600 docs) -> benchmark_results.csv
   .\benchmark bbcsport -> Stage 3 BBC Sport (bbcsport_flat) -> benchmark_stage3.csv*/

#include <stdio.h>
#include <string.h>
#include <time.h>
#include"file_reader.h"
#include"inverted_index.h"
#include"search.h"
#include"index_search.h"

#define MAX_SET_FOLDERS 3
#define MAX_SET_QUERIES 7
#define REPEATS 1000 //run each query this many times, then average
#define INDEX_REPEATS 100000 //index search is much faster so it needs more runs to measure

static Document collection[MAX_DOCS];
static IndexResult idx_results[MAX_DOCS];

//one benchmark setup: which folders, which queries, where to save
typedef struct{
    const char *name;
    const char *folders[MAX_SET_FOLDERS];
    int folder_count;
    const char *queries[MAX_SET_QUERIES];
    int query_count;
    const char *csv_name;
}BenchSet;

static const BenchSet sets[]={
    {"newsgroups",
        {"bench_docs/docs100", "bench_docs/docs300","bench_docs/docs600"},3, 
        {"space", "space shuttle", "space shuttle launch orbit", "car", "car engine", "car engine oil price", "quantumbanana"}, 7, "benchmark_results.csv"},
    {"bbcsport", 
        {"bbcsport_flat"},1,
        {"football", "match", "javelin", "world cup final", "quantumbanana", "six-nations", "goal goal"}, 7,"benchmark_stage3.csv"}
};
#define NUM_SETS 2

//times both searches for one query and writes one printed row + one CSV row
static void run_query(const char *folder, int n, const InvertedIndex *index, const char *text, FILE *csv){
    Query q;
    SearchResults res;
    clock_t start;
    double linear_ms, index_ms, speedup;
    int idx_count=0;
    int same, k ,r;
    query_parse(text, &q);
    search_results_init(&res);

    /*experiment A: linear search*/
    start = clock();
    for(r=0; r<REPEATS; r++){
        search_documents(collection, n, &q, &res);
    }
    linear_ms=(double)(clock()-start)/CLOCKS_PER_SEC*1000.0/REPEATS;

    /*experiment B: index search*/
    start = clock();
    for(r=0; r<INDEX_REPEATS; r++){
        idx_count=index_search(index, q.terms, q.term_count, idx_results);
    }
    index_ms=(double)(clock()-start)/CLOCKS_PER_SEC*1000.0/INDEX_REPEATS;

    //check: same nbr of matches and same top-10 scores
    same=(idx_count==res.count);
    for(k=0; same && k<res.count && k<10; k++){
        if(idx_results[k].score != res.results[k].score){
            same=0;
        }
    }
    speedup=(index_ms>0.0)? linear_ms/index_ms: 0.0;

    printf("%-28s %-5d %-7d %-11.4f %-11.5f %-9.1f %s\n", text, q.term_count, res.count, linear_ms, index_ms, speedup, same? "yes":"NO");
    fprintf(csv,"%s,%d,%ld,%ld,%.4f,%s,%d,%d,%.4f,%.5f,%.1f,%s\n", folder, n, index->unique_terms, index->total_postings, index->build_time, text, q.term_count, res.count, linear_ms, index_ms, speedup, same? "yes":"no");
    search_results_free(&res);
}

//load one folder, builds the index, then runs every query of the set
static void run_folder(const BenchSet *set, const  char *folder, FILE *csv){
    InvertedIndex index;
    int i;
    int n=loadDirectory(folder, collection, MAX_DOCS);
    if(n<=0){
        printf("Error: no documents loaded from %s\n",folder);
        return;
    }
    index_init(&index);
    if(!index_build(&index, collection, n)){
        freeDocuments(collection,n);
        return;
    }
    printf("\n===== %s: %d documents =====\n",folder,n);
    printf("Index build: %.3f s | unique terms %ld | postings %ld | memory %.1fKB\n", index.build_time, index.unique_terms, index.total_postings, index.memory_bytes/1024.0);
    printf("%-28s %-5s %-7s %-11s %-11s %-9s %s\n", "Query","Terms","Matches","Linear(ms)","Index(ms)", "Speed-up","Same?");

    for (i=0; i<set->query_count; i++){
        run_query(folder, n, &index, set->queries[i], csv);
    }
    index_free(&index);
    freeDocuments(collection,n);
}

//choose the benchmark set from the command line (default: newsgroups), then run every folder
int main(int argc, char *argv[]){
    const BenchSet *set=&sets[0];
    FILE *csv;
    int i;

    if(argc>1){
        set=NULL;
        for(i=0; i<NUM_SETS; i++){
            if (strcmp(argv[1],sets[i].name)==0){
                set=&sets[i];
            }
        }
        if(set==NULL){
            printf("Unknown benchmark '%s'. Use: newsgroups or bbcsport\n",argv[1]);
            return 1;
        }
    }

    if(load_stopwords("stopwords.txt")==0){
        printf("Warning: no stopwords loaded.\n");
    }
    csv=fopen(set->csv_name,"w");
    if(csv==NULL){
        printf("Error: cannot create %s (is it open in Excel?)\n", set->csv_name);
        return 1;
    }
    fprintf(csv,"folder,documents,unique_terms,postings,build_s,query,terms,matches,linear_ms,index_ms,speedup,same_results\n");
    printf("Benchmark set: %s\n", set->name);
    for(i=0; i<set->folder_count; i++){
        run_folder(set, set->folders[i],csv);
    
    }
    fclose(csv);
    printf("\nResults saved to %s\n",set->csv_name);
    return 0;
}

