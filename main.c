#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "file_reader.h"
#include "tokenizer.h"
#include "report.h"
#include "search.h"
#include "sort_util.h"
#include "index_file.h" 
#include "index_search.h"

#define DEFAULT_TOP_K 10        //default number of results shown

//holds the variables needed for menu
typedef struct {
    Document collection[MAX_DOCS];         //array of Document struct
    int doc_count;            //number of loaded documents
    int top_k;            //number of top k results to display
    char docs_dir[256];            //holds path of the loaded folder or index file
} App;


//removes \n and \r
static void trim_newline(char *s)
{
    size_t len;

    if (s == NULL) {
        return;
    }
    len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

//discards unread text if exeeds limit
static void flush_rest_of_line(void)
{
    int ch;

    while ((ch = getchar()) != '\n' && ch != EOF) {
    }
}

//print prompt and reads user input
static int read_line(const char *prompt, char *buf, size_t size)
{
    if (prompt != NULL) {
        printf("%s", prompt);
    }
    if (buf == NULL || size == 0) {
        return 0;
    }
    if (fgets(buf, (int)size, stdin) == NULL) {
        return 0;
    }
    if (strchr(buf, '\n') == NULL) {
        flush_rest_of_line();
    }
    trim_newline(buf);
    return 1;
}

//validates integer entered if it's within range
static int read_int_in_range(const char *prompt, int min_val, int max_val, int *out)
{
    char line[128];
    char *endptr;
    long val;

    if (!read_line(prompt, line, sizeof(line))) {
        return 0;
    }
    if (line[0] == '\0') {
        printf("Input cannot be empty.\n");
        return 1;
    }
    val = strtol(line, &endptr, 10);
    while (*endptr == ' ' || *endptr == '\t') {
        endptr++;
    }
    if (*endptr != '\0') {
        printf("Invalid number: \"%s\"\n", line);
        return 1;
    }
    if (val < min_val || val > max_val) {
        printf("Please enter a value between %d and %d.\n", min_val, max_val);
        return 1;
    }
    *out = (int)val;
    return 2;
}

//initialize App
static void app_init(App *app, const char *initial_dir)
{
    memset(app, 0, sizeof(*app));
    app->top_k = DEFAULT_TOP_K;
    snprintf(app->docs_dir, sizeof(app->docs_dir), "%s",
             (initial_dir != NULL && initial_dir[0] != '\0') ? initial_dir : "(none)");
}

//free documents and reset doc_count
static void app_clear_collection(App *app)
{
    if (app->doc_count > 0) {
        freeDocuments(app->collection, app->doc_count);
        app->doc_count = 0;
    }
}

//load all txt documents from folder and normalize document's words
static void app_load_collection(App *app, const char *folder)
{
    app_clear_collection(app);
    snprintf(app->docs_dir, sizeof(app->docs_dir), "%s", folder);
    app->doc_count = loadDirectory(app->docs_dir, app->collection, MAX_DOCS);
    if (app->doc_count <= 0) {
        printf("No documents loaded from \"%s\".\n", app->docs_dir);
        app->doc_count = 0;
        snprintf(app->docs_dir, sizeof(app->docs_dir), "(none)");
        return;
    }
    for (int i=0;i<app->doc_count;i++){
        normalizeDocument(&app->collection[i]);
    }
}

//run linear search, print top-k results and CSV export
static void handle_search(const App *app)
{
    char query_buf[MAX_QUERY_LEN];
    Query q;
    SearchResults res;

    if (app->doc_count <= 0) {
        printf("No documents loaded. Load a collection first (Option 1).\n");
        return;
    }
    if (app->collection[0].words == NULL){        //words is NULL when documents were restored from an index file (only metadata is kept), so linear search is unavailable
        printf("Use option 11 after loading an index.\n");
        return;
    }
    if (!read_line("Enter search query: ", query_buf, sizeof(query_buf))) {
        return;
    }

    search_results_init(&res);
    query_parse(query_buf, &q);

    if (q.term_count == 0) {
        printf("Query produced no searchable terms");
        if (q.stopwords_removed > 0) {
            printf(" (all terms were stopwords)");
        }
        printf(".\n");
        search_results_free(&res);
        return;
    }

    if (!search_documents(app->collection, app->doc_count, &q, &res)) {
        printf("Search failed due to memory allocation error.\n");
        search_results_free(&res);
        return;
    }

    search_print(stdout, &res, app->collection, app->doc_count, app->top_k);

    if (res.count > 0){
        char answer[8];

        for (;;){
            if (!read_line("Save these results to results.csv? (y/n): ", answer, sizeof(answer))){
                break;
            }
            if ((answer[0] == 'y' || answer[0] == 'Y') && answer[1] == '\0'){
                exportSearchResults("results.csv", &res, (Document *)app->collection, app->doc_count);
                break;
            }
            if ((answer[0] == 'n' || answer[0] == 'N') && answer[1] == '\0'){
                break;
            }
            printf("Invalid input. Please enter \'y\' or \'n\'.\n");
        }
    }
    
    search_results_free(&res);
}

//prompt for document ID and print full document
static void handle_view_document(const App *app)
{
    int doc_id = 0;
    int status;
    Document *doc;

    if (app->doc_count <= 0) {
        printf("No documents loaded. Load a collection first (Option 1).\n");
        return;
    }

    status = read_int_in_range("Enter document ID to view: ", 1, app->doc_count, &doc_id);
    if (status != 2) {
        return;
    }

    doc = findDocumentById((Document *)app->collection, app->doc_count, doc_id);
    if (doc == NULL) {
        printf("Document ID %d not found.\n", doc_id);
        return;
    }

    viewDocument(doc->filepath);
}

//prompt for document ID and prints first 10 lines and top 10 terms with most frequency
static void handle_preview_document(const App *app){
    int doc_id=0;
    Document *doc;

    if(app->doc_count<=0){
        printf("No documents loaded. Load a collection first (Option 1).\n");
        return;
    }
    if(read_int_in_range("Enter document ID to preview: ",1,app->doc_count,&doc_id)!=2){
        return;
    }
    doc = findDocumentById((Document *)app->collection, app->doc_count,doc_id);
    if(doc==NULL){
        printf("Document ID %d not found.\n",doc_id);
        return;
    }
    previewDocument(doc->filepath,10);
    writeTopTerms(stdout, doc, 10);
}

//inverted index search and print top-k matches
static void handle_index_search(const App *app, const InvertedIndex *index){
    char query_buf[MAX_QUERY_LEN];
    Query q;
    IndexResult *results;
    int count, i, limit;

    if (!index->built){
        printf("No index yet. Build (Option 8) or load (Option 10) an index first.\n");
        return;
    }
    if (!read_line("Enter search query: ", query_buf, sizeof(query_buf))){
        return;
    }
    query_parse(query_buf, &q);
    if (q.term_count == 0){
        printf("Query produced no searchable terms.\n");
        return;
    }
    results = malloc((size_t)(index->num_docs + 1) * sizeof(IndexResult));
    if (results==NULL){
        printf("Out of memory.\n");
        return;
    }
    count = index_search(index, q.terms, q.term_count, results);
    if (count <= 0){
        printf("No matching documents found.\n");
        free(results);
        return;
    }
    limit = (count < app->top_k) ? count : app->top_k;
    printf("Matches: %d (showing top %d)\n", count, limit);
    printf("%-6s %-8s %-8s %s\n", "Rank", "DocID", "Score", "File name");
    for (i=0; i < limit; i++){
        Document *doc = findDocumentById((Document *)app->collection, app->doc_count, results[i].doc_id);
        printf("%-6d %-8d %-8d %s\n", i+1, results[i].doc_id, results[i].score, doc != NULL ? doc->filename : "(unknown)");
    }
    free(results);
}

//menu display
static void print_menu(const App *app)
{
    printf("\n=== Document Search Menu ===\n");
    printf("Loaded docs: %d | Top-K: %d | Source: %s\n",
           app->doc_count, app->top_k, app->docs_dir);
    printf("1. Load document folder\n");
    printf("2. Search documents\n");
    printf("3. Collection statistics\n");
    printf("4. View document by ID\n");
    printf("5. Set Top-K results\n");
    printf("6. Preview document (preview + top terms)\n");
    printf("7. Save statistics report\n");
    printf("8. Build index\n");
    printf("9. Save index\n");
    printf("10. Load index\n");
    printf("11. Search with index\n");
    printf("0. Exit\n");
}

//entry point: loads stopwords and optional start folder, then runs the menu loop
int main(int argc, char *argv[])
{
    static App app;
    static Document temp_docs[MAX_DOCS];    //temporary buffer for loading index
    InvertedIndex index;
    const char *start_dir = (argc > 1) ? argv[1] : NULL;        //optional starting folder path from the command line

    load_stopwords("stopwords.txt");
    index_init(&index);
    app_init(&app, start_dir);
    if (start_dir != NULL){
        app_load_collection(&app, start_dir);
    }
    else{
        printf("No folder loaded. Use option 1 to load a folder (e.g. newsgroups, cranfield, bbcsport_flat).\n");
    }

    //main CLI loop
    for (;;) {
        int choice = -1;
        int status;

        //show status in header and validate menu option
        print_menu(&app);
        status = read_int_in_range("Choose an option: ", 0, 11, &choice);
        if (status == 0) {
            printf("\nInput stream ended. Exiting cleanly.\n");
            break;
        }
        if (status == 1) {
            continue;
        }

        if (choice == 0) {        //exit
            break;
        } else if (choice == 1) {            //loads new documents and remove previous index
            char folder_buf[256];
            if (!read_line("Enter folder path: ", folder_buf, sizeof(folder_buf))) {
                break;
            }
            if (folder_buf[0] == '\0') {
                printf("Folder path cannot be empty.\n");
            } else {
                index_free(&index);
                app_load_collection(&app, folder_buf);
            }
        } else if (choice == 2) {        //linear search
            handle_search(&app);
        } else if (choice == 3) {        //print collection stats, index stats and if index is built
            printCollectionStats(app.collection, app.doc_count);
            if (index.built) {
                writeIndexStatsFromIndex(stdout, &index);
            }
        } else if (choice == 4) {           //prints entire document
            handle_view_document(&app);
        } else if (choice == 5) {        //updates how many top k results are displayed
            int new_k = app.top_k;
            int k_status = read_int_in_range("Enter Top-K (1-100): ", 1, 100, &new_k);
            if (k_status == 0) {
                break;
            }
            if (k_status == 2) {
                app.top_k = new_k;
                printf("Top-K updated to %d.\n", app.top_k);
            }
        }else if(choice==6){            //preview first 10 lines and top 10 most frequent terms in document
            handle_preview_document(&app);
        }else if(choice==7){            //save statistics reports
            saveAllReports(app.collection, app.doc_count, &index);
        }else if (choice == 8) {            //build inverted index 
            if (app.doc_count <= 0) {
                printf("No documents loaded. Load a collection first (Option 1).\n");
            }else if(app.collection[0].words == NULL){        //documents came from an index file, so there are no words to index
                printf("Documents came from an index file. Load the folder again (Option 1) before building an index.\n"); 
            }else if (!index_build(&index, app.collection, app.doc_count)) {
                printf("Failed to build index.\n");
            }else{
                printf("Index built: %ld terms, %ld postings, %.3f s\n", index.unique_terms, index.total_postings, index.build_time);
            }
        } else if (choice == 9) {            //save built index to disk
            char path_buf[256];
            if (!index.built) {
                printf("No built index available to save.\n");
            } else if (read_line("Enter index file path to save: ", path_buf, sizeof(path_buf))) {
                if (path_buf[0] == '\0') {
                    printf("File path cannot be empty.\n");
                } else {
                    index_save(&index, app.collection, app.doc_count, path_buf);
                }
            }
        } else if (choice == 10) {       //loads the index file into temporary storage first so a missing or damaged file won't wipe out the current data
            char path_buf[256];            //buffer for index file path entered by user
            if (read_line("Enter index file path to load: ", path_buf, sizeof(path_buf))) {
                if (path_buf[0] == '\0') {
                    printf("File path cannot be empty.\n");
                } else{
                    FILE *check = fopen(path_buf, "rb");        //open in binary to check the file header
                    char magic[32] = "";                        //holds expected format signature token
                    int ver = -1;                    //holds expected index format version
                    if (check == NULL){
                        printf("Error: Cannot open index file \'%s\'. Current documents kept.\n", path_buf);
                    } else if (fscanf(check, "%31s %d", magic, &ver) != 2 || strcmp(magic, "DSIR_INDEX") != 0 || ver!= 1){            //checks whether the file starts with a valid index header before committing to a full load
                        fclose(check);
                        printf("Error: \'%s\' is not a valid index file. Current documents kept.\n", path_buf);
                    }else {
                        int loaded;            //number of documents loaded from the index file
                        InvertedIndex temp_index;        //temporary struct for index before replacing old index
                        fclose(check);            //close header so index_load can read from start
                        memset(temp_docs, 0, sizeof(temp_docs));        //clear data in temp_docs
                        index_init(&temp_index);
                        loaded = index_load(&temp_index, temp_docs, MAX_DOCS, path_buf);        //load index and document into buffer
                        if (loaded < 0) {        //handles if index_load fails
                            index_free(&temp_index);    //discards index if any
                            printf("Current documents and index kept.\n");        //perserve current index
                        }
                        else {
                            index_free(&index);        //free old index
                            index = temp_index;        //replaces old index with the new one
                            if (app.doc_count > 0){
                                freeDocuments(app.collection, app.doc_count);        //free old documents
                                app.doc_count = 0;
                            }
                            if (loaded > 0) {
                                memcpy(app.collection, temp_docs, (size_t)loaded * sizeof(Document));        //loads documents from temp_docs
                            }
                            app.doc_count = loaded;
                            snprintf(app.docs_dir, sizeof(app.docs_dir), "%.200s (index file)", path_buf);

                        }
                       
                        
                    }
                }
            }
        }else if (choice == 11){        //search using inverted index
            handle_index_search(&app, &index);
        }
    }

    index_free(&index);
    app_clear_collection(&app);
    return 0;
}


