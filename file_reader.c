#include "file_reader.h"
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

void processDocument(const char*filepath){
    FILE*file = fopen(filepath,"r");

    if (file == NULL){
        printf("Error: Cannot open file '%s'. Please check if it exists.\n",filepath);
        return;
    }
    printf("Successfully opened '%s'.\n",filepath);
    printf("---File Content---\n");

    int ch;
    
    while((ch=fgetc(file))!=EOF){
        putchar(ch);
    }
    printf("\n---------------\n");
    fclose(file);
    return;
}