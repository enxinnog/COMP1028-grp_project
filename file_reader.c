#include "file_reader.h"
#include <stdio.h>
#include <string.h>
#include <dirent.h>

void processDocument(const char*filepath,Document* doc){
    doc->word_count=0;

    FILE*file = fopen(filepath,"r");

    if (file == NULL){
        printf("Error: Cannot open file '%s'. Please check if it exists.\n",filepath);
        return;
    }

    char word[MAX_WORD_LEN];
    while (fscanf(file,"%49s",word)==1){
        if (strlen(word)>0 && doc->word_count<MAX_WORDS){
            strcpy(doc->words[doc->word_count],word);
            doc->word_count++;
            }
    }
    if (doc->word_count == 0){
        printf("Warning: File '%s' is empty.\n",filepath);
    }
    fclose(file);
}
int loadDirectory(const char*dirpath, Document collection[],int max_docs){
    DIR*dir;
    struct dirent*ent;
    int doc_count=0;

    if ((dir=opendir(dirpath))!=NULL){
        while ((ent=readdir(dir))!= NULL && doc_count<max_docs){
            size_t len = strlen(ent->d_name);
            if (len>=4 && strcmp(ent->d_name+len-4,".txt")==0){
                char full_path[256];
                snprintf(full_path,sizeof(full_path),"%s/%s",dirpath,ent->d_name);
                collection[doc_count].doc_id=doc_count+1;
                strcpy(collection[doc_count].filename,ent->d_name);
                strcpy(collection[doc_count].filepath,full_path);
                processDocument(full_path,&collection[doc_count]);

                doc_count++;
            }
        }
        closedir(dir);
    }else{
        printf("Error:Could not open directory '%s'\n",dirpath);
    }
    return doc_count;
}

void viewDocument(const char*filepath){
    FILE*file = fopen(filepath,"r");
    if (file==NULL){
        printf("Error: Cannot open file '%s' to view.\n",filepath);
        return;
    }

    printf("\n=====================Document:%s=====================\n",filepath);
    char line[256];
    while (fgets(line,sizeof(line),file)!=NULL){
        printf("%s",line);
    }
    printf("\n========================================================================\n\n");
    
    fclose(file);
}