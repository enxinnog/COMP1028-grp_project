#include "file_reader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void processDocument(const char*filepath,Document* doc){
    (*doc).word_count=0;

    FILE*file = fopen(filepath,"r");

    if (file == NULL){
        printf("Error: Cannot open file '%s'. Please check if it exists.\n",filepath);
        return;
    }

    char word[MAX_WORD_LEN];
    while (fscanf(file,"%49s",word)==1){
        if (strlen(word)>0 && (*doc).word_count<MAX_WORDS){
            strcpy((*doc).words[(*doc).word_count],word);
            (*doc).word_count++;
            }
    }
    fclose(file);
}