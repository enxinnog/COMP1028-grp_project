#include <stdio.h>
#include <stdlib.h>

int main(){
    const char*filepath="test_docs/dummy.txt";

    FILE*file = fopen(filepath,"r");

    if (file == NULL){
        printf("Error: Cannot open file '%s'. Please check if it exists.\n",filepath);
        return 1;
    }
    printf("Successfully opened '%s'.\n",filepath);
    printf("---File Content---\n");

    int ch;
    
    while((ch=fgetc(file))!=EOF){
        putchar(ch);
    }
    printf("\n---------------\n");
    fclose(file);
    return 0;
}