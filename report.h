#ifndef REPORT_H
#define REPORT_H
#include <stdio.h>
#include "file_reader.h" // the document struct
#include "search.h"   // SearchResults
#include "inverted_index.h" //InvertedIndex for the statistics
#define TOP_TERMS_DEFAULT 10
#define BAR_WIDTH 30


int countUniqueTerms(const Document*doc);   //number of different words in one documents
void printCollectionStats(Document collection[],int doc_count); // print collection statistics
void printDocumentStats(Document collection[],int doc_count,int max_rows);
void printOneDocumentStats(const Document*doc); // print the statistics of one document
long countCollectionUniqueTerms(Document collection[],int doc_count);

void writeCollectionStats(FILE*out, Document collection[],int doc_count);
int saveReportTxt(const char*filename,Document collection[],int doc_count,const InvertedIndex*index);
int saveReportCsv(const char*filename,Document collection[],int doc_count);
void writeIndexStats(FILE*out,Document collection[],int doc_count); //index statistics by sort and count
void writeIndexStatsFromIndex(FILE*out,const InvertedIndex*index);  //index statistics read from the built or loaded index
int saveSearchResultsCsv(const char*filename, const char*query,const int doc_ids[],const long scores[],int count,Document collection[],int doc_count);  //save ranked results as CSV
int saveAllReports(Document collection[],int doc_count,const InvertedIndex*index);
int exportSearchResults(const char*filename,const SearchResults*res,Document collection[],int doc_count);
void writeTopTerms(FILE*out,const Document*doc,int top_n);
#endif