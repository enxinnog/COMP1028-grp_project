#ifndef REPORT_H
#define REPORT_H
#include <stdio.h>
#include "file_reader.h" 
#include "search.h"   //we need the document struct

int countUniqueTerms(const Document*doc);
void printCollectionStats(Document collection[],int doc_count);
void printDocumentStats(Document collection[],int doc_count,int max_rows);
void printOneDocumentStats(const Document*doc);
long countCollectionUniqueTerms(Document collection[],int doc_count);

void writeCollectionStats(FILE*out, Document collection[],int doc_count);
int saveReportTxt(const char*filename,Document collection[],int doc_count);
int saveReportCsv(const char*filename,Document collection[],int doc_count);
void writeIndexStats(FILE*out,Document collection[],int doc_count);
int saveSearchResultsCsv(const char*filename, const char*query,const int doc_ids[],const long scores[],int count,Document collection[],int doc_count);
int saveAllReports(Document collection[],int doc_count);
int exportSearchResults(const char*filename,const SearchResults*res,Document collection[],int doc_count);
#endif