#ifndef REPORT_H
#define REPORT_H

#include "file_reader.h"    //we need the document struct

int countUniqueTerms(const Document*doc);
void printCollectionStats(Document collection[],int doc_count);
void printDocumentStats(Document collection[],int doc_count,int max_rows);
void printOneDocumentStats(const Document*doc);
long countCollectionUniqueTerms(Document collection[],int doc_count);
#endif