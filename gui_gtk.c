#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "file_reader.h"
#include "tokenizer.h"
#include "search.h"
#include "inverted_index.h"
#include "index_search.h"
#include "index_file.h"
#include "report.h"

#define PREVIEW_LINES 10

enum { COL_RANK, COL_DOCID, COL_SCORE, COL_FILE, NUM_COLS };

static Document collection[MAX_DOCS];
static int doc_count = 0;
static InvertedIndex app_index;
static char docs_dir[512] = "(none)";

static int *last_ids = NULL;
static long *last_scores = NULL;
static int last_count = 0;
static char last_query[MAX_QUERY_LEN] = "";
static Query last_parsed_query;
static int has_last_query = 0;

static GtkWidget *window;
static GtkWidget *entry_folder;
static GtkWidget *entry_query;
static GtkWidget *radio_index;
static GtkWidget *spin_topk;
static GtkWidget *spin_docid;
static GtkWidget *label_status;
static GtkWidget *log_view;
static GtkWidget *detail_view;
static GtkListStore *results_store;

static void appendText(GtkWidget *view, const char *text)
{
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(view));
    GtkTextIter end;
    gchar *valid = g_utf8_make_valid(text, -1);

    gtk_text_buffer_get_end_iter(buf, &end);
    gtk_text_buffer_insert(buf, &end, valid, -1);
    g_free(valid);
}

static void clearText(GtkWidget *view)
{
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(view)), "", -1);
}

static void logMsg(const char *text)
{
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(log_view));
    GtkTextIter end;

    appendText(log_view, text);
    appendText(log_view, "\n");
    gtk_text_buffer_get_end_iter(buf, &end);
    gtk_text_buffer_place_cursor(buf, &end);
    gtk_text_view_scroll_mark_onscreen(GTK_TEXT_VIEW(log_view), gtk_text_buffer_get_insert(buf));
}

static int temp_is_named = 0;
static FILE *openTemp(void)
{
    FILE *fp = tmpfile();
    temp_is_named = 0;
    if (fp == NULL) {
        fp = fopen("gui_temp.txt", "w+");
        temp_is_named = 1;
    }
    return fp;
}

static void showTemp(FILE *fp, GtkWidget *view)
{
    char line[1024];
    rewind(fp);
    while (fgets(line, sizeof(line), fp) != NULL) {
        appendText(view, line);
    }
    fclose(fp);
    if (temp_is_named) {
        remove("gui_temp.txt");
    }
}

static int wordsInMemory(void)
{
    return doc_count > 0 && collection[0].words != NULL;
}

static void updateStatus(void)
{
    char buf[700];
    gchar *valid;
    snprintf(buf, sizeof(buf), "Docs: %d  |  Index: %s  |  Source: %s%s",
             doc_count, app_index.built ? "built" : "not built", docs_dir,
             (doc_count > 0 && !wordsInMemory()) ? "  (loaded from index file)" : "");
    valid = g_utf8_make_valid(buf, -1);
    gtk_label_set_text(GTK_LABEL(label_status), valid);
    g_free(valid);
}

static void clearLastSearch(void)
{
    free(last_ids);
    free(last_scores);
    last_ids = NULL;
    last_scores = NULL;
    last_count = 0;
    last_query[0] = '\0';
    gtk_list_store_clear(results_store);
    has_last_query = 0;
}

static void clearCollection(void)
{
    if (doc_count > 0) {
        freeDocuments(collection, doc_count);
        doc_count = 0;
    }
}

static void loadFolder(const char *folder)
{
    char msg[700];
    int i;

    if (folder == NULL || folder[0] == '\0') {
        logMsg("Folder path cannot be empty.");
        return;
    }
    index_free(&app_index);
    clearCollection();
    clearLastSearch();
    clearText(detail_view);

    doc_count = loadDirectory(folder, collection, MAX_DOCS);
    if (doc_count <= 0) {
        doc_count = 0;
        snprintf(docs_dir, sizeof(docs_dir), "(none)");
        snprintf(msg, sizeof(msg), "No documents loaded from \"%s\".", folder);
        logMsg(msg);
        updateStatus();
        return;
    }
    for (i = 0; i < doc_count; i++) {
        normalizeDocument(&collection[i]);
    }
    snprintf(docs_dir, sizeof(docs_dir), "%s", folder);
    snprintf(msg, sizeof(msg), "Loaded %d document(s) from \"%s\".", doc_count, folder);
    logMsg(msg);
    updateStatus();
}

static void on_load(GtkWidget *w, gpointer data)
{
    (void)w;
    (void)data;
    loadFolder(gtk_entry_get_text(GTK_ENTRY(entry_folder)));
}

static void on_browse(GtkWidget *w, gpointer data)
{
    GtkWidget *dialog;
    (void)w;
    (void)data;

    dialog = gtk_file_chooser_dialog_new("Select document folder", GTK_WINDOW(window),
                                         GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
                                         "_Cancel", GTK_RESPONSE_CANCEL,
                                         "_Select", GTK_RESPONSE_ACCEPT, NULL);
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        if (path != NULL) {
            gtk_entry_set_text(GTK_ENTRY(entry_folder), path);
            loadFolder(path);
            g_free(path);
        }
    }
    gtk_widget_destroy(dialog);
}

static void on_build(GtkWidget *w, gpointer data)
{
    char msg[200];
    (void)w;
    (void)data;

    if (doc_count <= 0) {
        logMsg("No documents loaded. Load a folder first.");
        return;
    }
    if (!wordsInMemory()) {
        logMsg("Documents came from an index file. Load the folder again before building an index.");
        return;
    }
    if (!index_build(&app_index, collection, doc_count)) {
        logMsg("Failed to build index.");
        return;
    }
    snprintf(msg, sizeof(msg), "Index built: %ld terms, %ld postings, %.3f s",
             app_index.unique_terms, app_index.total_postings, app_index.build_time);
    logMsg(msg);
    updateStatus();
}

static void on_save_index(GtkWidget *w, gpointer data)
{
    GtkWidget *dialog;
    (void)w;
    (void)data;

    if (!app_index.built) {
        logMsg("No built index available to save. Build or load an index first.");
        return;
    }
    dialog = gtk_file_chooser_dialog_new("Save index file", GTK_WINDOW(window),
                                         GTK_FILE_CHOOSER_ACTION_SAVE,
                                         "_Cancel", GTK_RESPONSE_CANCEL,
                                         "_Save", GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dialog), TRUE);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dialog), "index.txt");
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        if (path != NULL) {
            char msg[700];
            if (index_save(&app_index, collection, doc_count, path)) {
                snprintf(msg, sizeof(msg), "Index saved to \"%s\".", path);
            } else {
                snprintf(msg, sizeof(msg), "Could not save the index to \"%s\".", path);
            }
            logMsg(msg);
            g_free(path);
        }
    }
    gtk_widget_destroy(dialog);
}

static void loadIndexFile(const char *path)
{
    char msg[700];
    FILE *check;
    int loaded;
    static Document temp_docs[MAX_DOCS];
    InvertedIndex temp_index;
    char magic[32];
    int ver = 0;

    check = fopen(path, "rb");
    if (check == NULL || fscanf(check, "%31s %d", magic, &ver) != 2 ||
        strcmp(magic, "DSIR_INDEX") != 0 || ver != 1) {
        if (check != NULL) fclose(check);
        logMsg("Not a valid index file. Current documents and index kept.");
        return;
    }
    fclose(check);

    memset(temp_docs, 0, sizeof(temp_docs));
    index_init(&temp_index);
    loaded = index_load(&temp_index, temp_docs, MAX_DOCS, path);
    if (loaded < 0) {
        index_free(&temp_index);
        logMsg("Failed to load the index file. Current documents and index kept.");
        return;
    }

    clearCollection();
    clearLastSearch();
    clearText(detail_view);
    index_free(&app_index);
    app_index = temp_index;
    if (loaded > 0) memcpy(collection, temp_docs, (size_t)loaded * sizeof(Document));
    doc_count = loaded;
    snprintf(docs_dir, sizeof(docs_dir), "%s", path);
    snprintf(msg, sizeof(msg), "Index loaded: %d documents, %ld terms. Use Index search.",
             doc_count, app_index.unique_terms);
    logMsg(msg);
    updateStatus();
}

static void on_load_index(GtkWidget *w, gpointer data)
{
    GtkWidget *dialog;
    (void)w;
    (void)data;

    dialog = gtk_file_chooser_dialog_new("Load index file", GTK_WINDOW(window),
                                         GTK_FILE_CHOOSER_ACTION_OPEN,
                                         "_Cancel", GTK_RESPONSE_CANCEL,
                                         "_Open", GTK_RESPONSE_ACCEPT, NULL);
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        if (path != NULL) {
            loadIndexFile(path);
            g_free(path);
        }
    }
    gtk_widget_destroy(dialog);
}

static void addRow(int rank, int doc_id, long score)
{
    GtkTreeIter iter;
    char r[16], id[16], sc[24];
    gchar *name;
    Document *doc = findDocumentById(collection, doc_count, doc_id);

    snprintf(r, sizeof(r), "%d", rank);
    snprintf(id, sizeof(id), "%d", doc_id);
    snprintf(sc, sizeof(sc), "%ld", score);
    name = g_utf8_make_valid(doc != NULL ? doc->filename : "(unknown)", -1);
    gtk_list_store_append(results_store, &iter);
    gtk_list_store_set(results_store, &iter, COL_RANK, r, COL_DOCID, id,
                       COL_SCORE, sc, COL_FILE, name, -1);
    g_free(name);
}

static int keepResults(int count)
{
    last_ids = malloc((size_t)count * sizeof(int));
    last_scores = malloc((size_t)count * sizeof(long));
    if (last_ids == NULL || last_scores == NULL) {
        free(last_ids);
        free(last_scores);
        last_ids = NULL;
        last_scores = NULL;
        last_count = 0;
        return 0;
    }
    last_count = count;
    return 1;
}

static void linearSearch(const Query *q, int top_k)
{
    SearchResults res;
    char msg[200];
    int i, limit;

    if (doc_count <= 0) {
        logMsg("No documents loaded. Load a folder first.");
        return;
    }
    if (!wordsInMemory()) {
        logMsg("Documents came from an index file. Use Index search, or load the folder again.");
        return;
    }
    search_results_init(&res);
    gint64 t0 = g_get_monotonic_time();
    int ok = search_documents(collection, doc_count, q, &res);
    double elapsed_ms = (g_get_monotonic_time() - t0) / 1000.0;

    if (!ok) {
        logMsg("Search failed due to memory allocation error.");
        search_results_free(&res);
        return;
    }
    if (res.count == 0) {
        logMsg("No matching documents found.");
        search_results_free(&res);
        return;
    }
    limit = (res.count < top_k) ? res.count : top_k;
    for (i = 0; i < limit; i++) {
        addRow(i + 1, res.results[i].doc_id, res.results[i].score);
    }
    if (keepResults(res.count)) {
        for (i = 0; i < res.count; i++) {
            last_ids[i] = res.results[i].doc_id;
            last_scores[i] = res.results[i].score;
        }
    }
    snprintf(msg, sizeof(msg), "Linear search: %d matches (showing top %d) in %.2f ms.", res.count, limit, elapsed_ms);
    logMsg(msg);
    search_results_free(&res);
}

static void indexSearch(Query *q, int top_k)
{
    IndexResult *results;
    char msg[200];
    int i, count, limit;

    if (!app_index.built) {
        logMsg("No index yet. Build or load an index first.");
        return;
    }
    results = malloc((size_t)(app_index.num_docs + 1) * sizeof(IndexResult));
    if (results == NULL) {
        logMsg("Out of memory.");
        return;
    }
    gint64 t0 = g_get_monotonic_time();
    count = index_search(&app_index, q->terms, q->term_count, results);
    double elapsed_ms = (g_get_monotonic_time() - t0) / 1000.0;
    if (count <= 0) {
        logMsg("No matching documents found.");
        free(results);
        return;
    }
    limit = (count < top_k) ? count : top_k;
    for (i = 0; i < limit; i++) {
        addRow(i + 1, results[i].doc_id, (long)results[i].score);
    }
    if (keepResults(count)) {
        for (i = 0; i < count; i++) {
            last_ids[i] = results[i].doc_id;
            last_scores[i] = (long)results[i].score;
        }
    }
    snprintf(msg, sizeof(msg), "Index search: %d matches (showing top %d) in %.2f ms.", count, limit, elapsed_ms);
    logMsg(msg);
    free(results);
}

static void on_search(GtkWidget *w, gpointer data)
{
    Query q;
    int top_k;
    const char *text;
    (void)w;
    (void)data;

    clearLastSearch();
    top_k = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(spin_topk));
    text = gtk_entry_get_text(GTK_ENTRY(entry_query));
    query_parse(text, &q);
    if (q.term_count == 0) {
        logMsg(q.stopwords_removed > 0 ? "Query produced no searchable terms (all terms were stopwords)."
                                       : "Query produced no searchable terms.");
        return;
    }
    last_parsed_query = q;
    has_last_query = 1;
    snprintf(last_query, sizeof(last_query), "%s", text);
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(radio_index))) {
        indexSearch(&q, top_k);
    } else {
        linearSearch(&q, top_k);
    }
}

static void on_export(GtkWidget *w, gpointer data)
{
    (void)w;
    (void)data;

    if (last_count <= 0) {
        logMsg("No search results to export. Run a search with matches first.");
        return;
    }
    if (saveSearchResultsCsv("results.csv", last_query, last_ids, last_scores, last_count,
                             collection, doc_count)) {
        char msg[200];
        snprintf(msg, sizeof(msg), "Saved %d result(s) to results.csv.", last_count);
        logMsg(msg);
    } else {
        logMsg("Could not create results.csv (is it open in another program?).");
    }
}

static void highlightQueryTerms(GtkWidget *view, const Query *q)
{
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(view));
    GtkTextTagTable *table = gtk_text_buffer_get_tag_table(buf);
    GtkTextTag *tag = gtk_text_tag_table_lookup(table, "hl_term");
    GtkTextIter start, end, match_start, match_end;
    int i;

    if (tag == NULL) {
        tag = gtk_text_buffer_create_tag(buf, "hl_term",
                                       "background", "#fff59d",
                                       "foreground", "#000000",
                                       "weight", PANGO_WEIGHT_BOLD,
                                       NULL);
    }
    gtk_text_buffer_get_bounds(buf, &start, &end);
    gtk_text_buffer_remove_tag(buf, tag, &start, &end);

    if (!has_last_query || q == NULL) {
        return;
    }
    for (i = 0; i < q->term_count; i++) {
        const char *term = q->terms[i];
        GtkTextIter search_from = start;
        if (term == NULL || term[0] == '\0') {
            continue;
        }
        while (gtk_text_iter_forward_search(&search_from, term,
                                              GTK_TEXT_SEARCH_CASE_INSENSITIVE,
                                              &match_start, &match_end, &end)) {
            gtk_text_buffer_apply_tag(buf, tag, &match_start, &match_end);
            search_from = match_end;
        }
    }
}

static void showFile(int doc_id, int max_lines)
{
    Document *doc;
    FILE *fp, *tmp;
    char line[1024];
    char header[700];
    int shown = 0;

    clearText(detail_view);
    if (doc_count <= 0) {
        logMsg("No documents loaded. Load a folder first.");
        return;
    }
    doc = findDocumentById(collection, doc_count, doc_id);
    if (doc == NULL) {
        snprintf(header, sizeof(header), "Document ID %d not found (valid IDs: 1-%d).", doc_id, doc_count);
        logMsg(header);
        return;
    }

    if (max_lines > 0) {
        snprintf(header, sizeof(header), "--- Preview: %s (first %d lines) ---\n", doc->filepath, max_lines);
    } else {
        snprintf(header, sizeof(header), "--- Document %d: %s ---\n", doc->doc_id, doc->filepath);
    }
    appendText(detail_view, header);

    fp = fopen(doc->filepath, "r");
    if (fp == NULL) {
        appendText(detail_view, "(cannot open the file)\n");
        return;
    }
    while ((max_lines <= 0 || shown < max_lines) && fgets(line, sizeof(line), fp) != NULL) {
        appendText(detail_view, line);
        if (strchr(line, '\n') != NULL) {
            shown++;
        }
    }
    if (max_lines > 0) {
        if (fgetc(fp) != EOF) {
            appendText(detail_view, "...(more not shown)\n");
        } else if (shown == 0) {
            appendText(detail_view, "(empty file)\n");
        }
    } else if (shown == 0) {
        appendText(detail_view, "(empty file)\n");
    }
    fclose(fp);

    if (max_lines > 0) {
        tmp = openTemp();
        if (tmp != NULL) {
            writeTopTerms(tmp, doc, 10);
            showTemp(tmp, detail_view);
        }
    }

    highlightQueryTerms(detail_view, &last_parsed_query);
}

static void on_view(GtkWidget *w, gpointer data)
{
    (void)w;
    (void)data;
    showFile(gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(spin_docid)), 0);
}

static void on_preview(GtkWidget *w, gpointer data)
{
    (void)w;
    (void)data;
    showFile(gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(spin_docid)), PREVIEW_LINES);
}

static void on_row_activated(GtkTreeView *tree, GtkTreePath *path, GtkTreeViewColumn *col, gpointer data)
{
    GtkTreeModel *model = gtk_tree_view_get_model(tree);
    GtkTreeIter iter;
    gchar *id_text = NULL;
    (void)col;
    (void)data;

    if (gtk_tree_model_get_iter(model, &iter, path)) {
        gtk_tree_model_get(model, &iter, COL_DOCID, &id_text, -1);
        if (id_text != NULL) {
            int doc_id = atoi(id_text);
            gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_docid), doc_id);
            showFile(doc_id, PREVIEW_LINES);
            g_free(id_text);
        }
    }
}

static void on_stats(GtkWidget *w, gpointer data)
{
    FILE *tmp;
    (void)w;
    (void)data;

    clearText(detail_view);
    tmp = openTemp();
    if (tmp == NULL) {
        logMsg("Cannot create a temporary file for the statistics.");
        return;
    }
    writeCollectionStats(tmp, collection, doc_count);
    if (app_index.built) {
        writeIndexStatsFromIndex(tmp, &app_index);
    }
    showTemp(tmp, detail_view);
}

static void on_save_report(GtkWidget *w, gpointer data)
{
    (void)w;
    (void)data;

    if (doc_count <= 0) {
        logMsg("No documents loaded. Load a folder first.");
        return;
    }
    if (saveAllReports(collection, doc_count, &app_index)) {
        logMsg("Saved report.txt and report.csv.");
    } else {
        logMsg("Could not save the report files (are they open in another program?).");
    }
}

static void on_destroy(GtkWidget *w, gpointer data)
{
    (void)w;
    (void)data;
    free(last_ids);
    free(last_scores);
    index_free(&app_index);
    clearCollection();
    gtk_main_quit();
}

static void addColumn(GtkWidget *tree, const char *title, int col)
{
    GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
    GtkTreeViewColumn *column = gtk_tree_view_column_new_with_attributes(title, renderer, "text", col, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(tree), column);
}

static GtkWidget *makeTextArea(GtkWidget **view_out)
{
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    GtkWidget *view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(view), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(view), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(view), TRUE);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scroll), view);
    *view_out = view;
    return scroll;
}

static void addButton(GtkWidget *row, const char *label, GCallback handler)
{
    GtkWidget *btn = gtk_button_new_with_label(label);
    gtk_box_pack_start(GTK_BOX(row), btn, FALSE, FALSE, 0);
    g_signal_connect(btn, "clicked", handler, NULL);
}

int main(int argc, char *argv[])
{
    GtkWidget *vbox, *row1, *row2, *row3, *middle, *scroll_results, *scroll_detail, *scroll_log, *tree;
    GtkWidget *radio_linear;

    gtk_init(&argc, &argv);
    index_init(&app_index);

    window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Document Search System");
    gtk_window_set_default_size(GTK_WINDOW(window), 1050, 680);
    g_signal_connect(window, "destroy", G_CALLBACK(on_destroy), NULL);

    vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);
    gtk_container_add(GTK_CONTAINER(window), vbox);

    row1 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_pack_start(GTK_BOX(vbox), row1, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(row1), gtk_label_new("Folder"), FALSE, FALSE, 0);
    entry_folder = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(entry_folder), "newsgroups");
    gtk_box_pack_start(GTK_BOX(row1), entry_folder, TRUE, TRUE, 0);
    addButton(row1, "Browse...", G_CALLBACK(on_browse));
    addButton(row1, "Load", G_CALLBACK(on_load));
    addButton(row1, "Build index", G_CALLBACK(on_build));
    addButton(row1, "Save index...", G_CALLBACK(on_save_index));
    addButton(row1, "Load index...", G_CALLBACK(on_load_index));

    row2 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_pack_start(GTK_BOX(vbox), row2, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(row2), gtk_label_new("Query"), FALSE, FALSE, 0);
    entry_query = gtk_entry_new();
    gtk_box_pack_start(GTK_BOX(row2), entry_query, TRUE, TRUE, 0);
    radio_linear = gtk_radio_button_new_with_label(NULL, "Linear");
    radio_index = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(radio_linear), "Index");
    gtk_box_pack_start(GTK_BOX(row2), radio_linear, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(row2), radio_index, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(row2), gtk_label_new("Top-K"), FALSE, FALSE, 0);
    spin_topk = gtk_spin_button_new_with_range(1, 100, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_topk), 10);
    gtk_box_pack_start(GTK_BOX(row2), spin_topk, FALSE, FALSE, 0);
    addButton(row2, "Search", G_CALLBACK(on_search));
    addButton(row2, "Export results.csv", G_CALLBACK(on_export));
    g_signal_connect(entry_query, "activate", G_CALLBACK(on_search), NULL);

    row3 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_pack_start(GTK_BOX(vbox), row3, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(row3), gtk_label_new("Doc ID"), FALSE, FALSE, 0);
    spin_docid = gtk_spin_button_new_with_range(1, MAX_DOCS, 1);
    gtk_box_pack_start(GTK_BOX(row3), spin_docid, FALSE, FALSE, 0);
    addButton(row3, "View", G_CALLBACK(on_view));
    addButton(row3, "Preview + top terms", G_CALLBACK(on_preview));
    addButton(row3, "Statistics", G_CALLBACK(on_stats));
    addButton(row3, "Save report", G_CALLBACK(on_save_report));
    gtk_box_pack_start(GTK_BOX(row3), gtk_label_new("(double-click a result to preview it)"), FALSE, FALSE, 0);

    middle = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(vbox), middle, TRUE, TRUE, 0);

    results_store = gtk_list_store_new(NUM_COLS, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(results_store));
    g_object_unref(results_store);
    addColumn(tree, "Rank", COL_RANK);
    addColumn(tree, "Doc ID", COL_DOCID);
    addColumn(tree, "Score", COL_SCORE);
    addColumn(tree, "File name", COL_FILE);
    g_signal_connect(tree, "row-activated", G_CALLBACK(on_row_activated), NULL);
    scroll_results = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll_results), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scroll_results), tree);
    gtk_box_pack_start(GTK_BOX(middle), scroll_results, TRUE, TRUE, 0);

    scroll_detail = makeTextArea(&detail_view);
    gtk_box_pack_start(GTK_BOX(middle), scroll_detail, TRUE, TRUE, 0);

    scroll_log = makeTextArea(&log_view);
    gtk_widget_set_size_request(scroll_log, -1, 110);
    gtk_box_pack_start(GTK_BOX(vbox), scroll_log, FALSE, TRUE, 0);

    label_status = gtk_label_new("");
    gtk_widget_set_halign(label_status, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), label_status, FALSE, FALSE, 0);

    if (load_stopwords("stopwords.txt") == 0) {
        logMsg("Warning: stopwords.txt not found - run the program from the project folder.");
    }
    updateStatus();

    gtk_widget_show_all(window);
    gtk_main();
    return 0;
}

