# COMP1028-grp_project
## Document Search and Information Retrieval System in C

A command-line search engine written in C. It loads a folder of .txt documents, cleans the text (lowercase, removes symbols and stopwords), builds an inverted index, and lets the user search, view documents, see statistics and save reports. It compares two search methods:

- **Experiment A** - linear search: reads every word of every document.

- **Experiment B** - index search: looks words up in an inverted index (binary search tree + posting lists).

Both methods return the same results; the index is much faster.

## Team

Lim En Xin - 20802153 - Inverted index, index save/ load, index search

Chan Jun Enn - 20801736 - File I/O and document management, statistics and report, dataset preparation

Yong Chen Sia - 20797814 - Tokenizer, stopwords, evaluation, benchmark

Sim Xi Ee - 20800885 - Main menu, search, sorting, GTK GUI

## Requirements
- GCC (tested on Windows and macOS)

- Run all commands from the project's top folder, so the program can find stopwords.txt and the dataset folders.

## Build and run the main program
A prebuilt Windows program, ```search_system.exe```, is included. Run it from the project's top folder:
```
.\search_system newsgroups
```
To rebuild it, use the command below.

Command:
```
gcc -Wall -Wextra main.c file_reader.c tokenizer.c inverted_index.c search.c sort_util.c report.c index_file.c index_search.c -o search_system
.\search_system newsgroups
```
On macOS use ./search_system newsgroups. The folder name is optional; without it the program starts with no documents loaded, and you can load a folder with option 1.

## Build and run the GUI (optional)
A GTK 3 window with the same features as the menu program. It needs the GTK 3 libraries, so build and run it in the **MSYS2 UCRT64** terminal (not PowerShell).

First time only (install GTK, pkg-config and gcc; press Enter / Y when asked):
```
pacman -S --needed mingw-w64-ucrt-x86_64-gtk3 mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-gcc
```

Build and run (first go to the project folder, e.g. cd /d/COMP1028-grp_project):
```
gcc -Wall -Wextra gui_gtk.c file_reader.c tokenizer.c search.c sort_util.c inverted_index.c index_search.c index_file.c report.c -o search_gui $(pkg-config --cflags --libs gtk+-3.0)
./search_gui.exe
```

If `pkg-config: command not found` or `gtk/gtk.h: No such file` appears, use the terminal labelled UCRT64 or run the install command again.

## Menu
1 - Load a document folder (also reads .txt files one subfolder deep)

2 - Search documents - linear search (Experiment A); results can be saved to results.csv

3 - Collection statistics

4 - View a document by ID

5 - Set Top-K (how many results to show, 1-100)

6 - Preview a document (first 10 lines) and its top 10 terms

7 - Save statistics report (report.txt, report.csv)

8 - Build the inverted index

9 - Save the index to a file

10 - Load an index from a file

11 - Search with the index (Experiment B)

0 - Exit

After loading an index (10), use option 11 to search. To build a new index, load the folder again with option 1.

## Index file format
Option 9 saves the index to a text file and option 10 loads it back (index_file.c). The file looks like this: 

| Line | Meaning |
|---|---|
| `DSIR_INDEX 1` | Header and version; a file without it is rejected |
| `DOCS n` | n document lines follow |
| `id words unique status name path` (tab-separated) | One document (status 0 = normal, 1 = empty) |
| `TERMS t p` | t term lines with p postings in total follow | 
| `term doc_freq id:freq id:freq ...` | One term and its posting list, e.g. `abandoned 2 314:2 436:1` |
| `END` | End marker; if missing, the file is reported as incomplete |

See Appendix A of the report for details.

## Other programs
Each of these has its own main(), so build them separately (do not include main.c).

##### cran_split - Splits the Cranfield XML into 1400 document files (the cranfield/ folder must already exist; it is in the repo)
```
gcc -Wall -Wextra cran_split.c -o cran_split
.\cran_split
```
##### evaluate - Stage 2: runs the 225 Cranfield queries and measures P@5, P@10, Recall@10 and MRR -> cranfield_results.csv
```
gcc -Wall -Wextra evaluate.c file_reader.c tokenizer.c search.c sort_util.c -o evaluate 
.\evaluate  
```
##### benchmark - Experiment A vs B timing
```
gcc -Wall -Wextra benchmark.c file_reader.c tokenizer.c inverted_index.c search.c sort_util.c index_search.c -o benchmark
.\benchmark            (newsgroups 100/300/600 docs -> benchmark_results.csv)
.\benchmark bbcsport   (Stage 3 BBC Sport -> benchmark_stage3.csv)
```

##### stage1_test - Stage 1: tokenizer word counts per file -> stage1_results.csv
```
gcc -Wall -Wextra stage1_test.c tokenizer.c file_reader.c -o stage1_test
.\stage1_test newsgroups
```

##### Unit tests - one program per module
Build and run each test separately (do not include main.c).
```
gcc -Wall -Wextra test_tokenizer.c tokenizer.c file_reader.c -o test_tokenizer
.\test_tokenizer                     (expected: 12 passed, 0 failed)

gcc -Wall -Wextra test_queries.c tokenizer.c -o test_queries
.\test_queries                       (expected: 14 passed, 0 failed)

gcc -Wall -Wextra test_file_reader.c file_reader.c -o test_file_reader
.\test_file_reader test_docs         (lists the 10 test files, 5034 words; then enter a document ID 1-10)

gcc -Wall -Wextra test_inverted_index.c inverted_index.c tokenizer.c file_reader.c -o test_inverted_index
.\test_inverted_index test_docs      (terms and unique terms per test file)

gcc -Wall -Wextra test_index_file.c index_file.c inverted_index.c tokenizer.c file_reader.c -o test_index_file
.\test_index_file test_docs          (save/load, plus missing, damaged and non-index files)

gcc -Wall -Wextra test_report.c report.c inverted_index.c tokenizer.c file_reader.c -o test_report
.\test_report test_docs              (statistics and report export; then enter a document ID 1-10)

gcc -Wall -Wextra test_report_menu.c report.c search.c sort_util.c inverted_index.c tokenizer.c file_reader.c -o test_report_menu
.\test_report_menu                   (uses td2/)

gcc -Wall -Wextra test_search_report.c report.c search.c sort_util.c inverted_index.c tokenizer.c file_reader.c -o test_search_report
.\test_search_report                 (uses td2/)
```

## Project structure
main.c - Menu program

gui_gtk.c - GTK 3 graphical interface (same modules as the menu program)

file_reader.c/h - Loading folders and files, Document struct, view and preview

tokenizer.c/.h - Tokenizing, lowercasing, stopword removal

search.c/h - Query parsing and linear search (Experiment A)

sort_util.c/h - Merge sort used to rank results

inverted_index.c/h - Inverted index (binary search tree + posting lists)

index_search.c/h - Index search (Experiment B)

index_file.c/h - Save and load the index

report.c/h - Statistics, top terms, report and CSV output

evaluate.c - Stage 2: Cranfield evaluation (P@5, P@10, Recall@10, MRR)

benchmark.c - Experiment A vs B: linear search vs inverted index timing (.\benchmark for newsgroups, .\benchmark bbcsport for Stage 3)

stage1_test.c - Stage 1: tokenizer word counts per file

cran_split.c - Splits the Cranfield XML into 1400 document files

test_tokenizer.c, test_queries.c, test_file_reader.c, test_inverted_index.c, test_index_file.c, test_report.c, test_report_menu.c, test_search_report.c - Unit tests for each module

stopwords.txt - Stopword list

test_docs/ - Small test files, including edge cases

td2/ - 3 tiny files used by test_report_menu and test_search_report

newsgroups/ - Stage 1 dataset: 600 files from 20 Newsgroups

cranfield/ - Stage 2 documents: 1400 files made by cran_split

cranfield_raw/ - Original Cranfield files (cran.all.1400.xml, 225 queries, relevance judgements)

bbcsport_flat/ - Stage 3 dataset: BBCSport (737 articles, named category_NNN.txt)

bench_docs/ - docs100/ docs300/ docs600: random subsets of newsgroups for the benchmark

report_bbcsport.txt, report_bbcsport.csv - statistics report for the BBCSport dataset (made with option 7)

## Datasets
**Stage1** - 20 Newsgroups: 600 posts, 20268 unique terms after cleaning (143,599 after), 20268 unique terms after cleaning. Run ```.\stage1_test newsgroups ```to reproduce these counts.

**Stage2** - Cranfield: cran.all.1400.xml, cran.qry.xml, cranqrel.trec.txt, stored in cranfield_raw/. Split with cran_split, so file cran_0001.txt has document ID 1, matching the relevance file. Documents 471 and 995 are empty.

**Stage3** - BBCSport: Flattened from the five category folders into bbcsport_flat/. 737 docs, 13167 unique terms.

## Result summary
**Stage1**: Option 2 and option 11 give the same matches and scores (e.g. space shuttle: 47 matches, top scores 74/70/57); index search 374-1176 x faster than linear search (537-994 x at 600 documents)

**Stage2**: Cranfield, 225 queries: mean P@5 0.1742, P@10 0.1418, Recall@10 0.2391, MRR 0.3808

**Stage3**: BBCSport: index search 80-1,026 x faster than linear search, same results on all queries

Speed-up figures are medians of 3 runs (runB1-3.csv, runS1-3.csv; worked in benchmark_B_check.xlsx and benchmark_stage3_check.xlsx). benchmark_results.csv and benchmark_stage3.csv are the latest single run, so their numbers differ slightly. 

## Known limitations
- Each document is read up to MAX_WORDS (5000) words; longer documents are cut (9 in newsgroups).

- Ranking uses plain term frequency (no TF-IDF or length normalisation), so long documents can rank above more relevant short ones.

- Email headers in newsgroups posts are indexed as normal words.

- After loading an index from a file, document words are not in memory, so linear search (option 2) and preview top terms are not available until the folder is loaded again. Collection statistics show "n/a" for unique terms and cut documents; index statistics and the report table use the values stored in the index.

- Queries longer than 255 characters are cut, so the last word can be cut in half (3 of the 225 Cranfield queries).

