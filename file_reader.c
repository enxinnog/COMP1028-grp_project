#include "file_reader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>

static int hasTxtExtension(const char*name){
    size_t len = strlen(name);
    const char*ext = ".txt";
    size_t i;

    if(len<5){
        return 0;
    }
    for (i=0;i<4;i++){
        if (tolower((unsigned char)name[len-4+i])!=ext[i]){
            return 0;
        }
    }
    return 1;
}

static int isRegularFile(const char*path){
    struct stat st;
    if (stat(path,&st)!=0){
        return 0;
    }
    return S_ISREG(st.st_mode);
}

static int compareNames (const void*a,const void*b){
    return strcmp(*(const char*const*)a,*(const char*const*)b);
}

static void skipBOM(FILE*file){
    unsigned char bom[3];
    if (fread(bom,1,3,file)!=3 || bom[0]!=0xEF || bom[1]!=0xBB || bom[2]!=0xBF){
        rewind(file);
    }
}

int processDocument(const char*filepath,Document* doc){
    char word[MAX_WORD_LEN];
    FILE*file;
    int c;

    doc->words=NULL;
    doc->word_count=0;
    doc->truncated_words=0;
    doc->file_size=0;
    doc->status=DOC_EMPTY;

    file = fopen(filepath,"r");
    if (file == NULL){
        fprintf(stderr,"Error: Cannot open file '%s'. Please check if it exists.\n",filepath);
        return DOC_UNREADABLE;
    }

    if (fseek(file,0,SEEK_END)==0){
        doc->file_size=ftell(file);
    }
    rewind(file);
    skipBOM(file);
    
    doc->words=malloc(MAX_WORDS*sizeof*doc->words);
    if (doc->words==NULL){
        fprintf(stderr,"Error: Out of memory for '%s'.\n",filepath);
        fclose(file);
        return DOC_UNREADABLE;
    }

    while (fscanf(file,"%49s",word)==1){
        c=fgetc(file);
        if (c!=EOF && !isspace(c)){
            doc->truncated_words++;
            while ((c=fgetc(file))!=EOF && !isspace(c)){
                ;
            }
        }
        if (doc->word_count>=MAX_WORDS){
            printf("Warning: '%s' has more than %d words; only the first %d were loaded.\n", filepath,MAX_WORDS,MAX_WORDS);
            break;
        }
        strcpy(doc->words[doc->word_count],word);
        doc->word_count++;
    }
    if (ferror(file)){
        fprintf(stderr,"Error: Failed while reading '%s'.\n",filepath);
        fclose(file);
        free(doc->words);
        doc->words=NULL;
        doc->word_count=0;
        return DOC_UNREADABLE;
    }
    fclose(file);

    if (doc->truncated_words>0){
        printf("Warning: %d word(s) in '%s' were longer than %d characters and were shortened.\n",doc->truncated_words,filepath,MAX_WORD_LEN-1);
    }

    if (doc->word_count == 0){
        printf("Warning: File '%s' is empty.\n",filepath);
        doc->status=DOC_EMPTY;
    }else{
        doc->status=DOC_NORMAL;
    }
    return doc->status;
}
int loadDirectory(const char*dirpath, Document collection[],int max_docs){
    DIR*dir;
    struct dirent*ent;
    char**names=NULL;
    int name_count=0,name_cap=0;
    int doc_count=0;
    int skipped=0;
    int i;
    size_t dir_len;
    const char*sep;

    if (dirpath==NULL || dirpath[0]=='\0'){
        fprintf(stderr,"Error: No directory given.\n");
        return 0;
    }

    if ((dir=opendir(dirpath))==NULL){
        fprintf(stderr,"Error: Could not open directory '%s'\n",dirpath);
        return 0;
    }
    while ((ent=readdir(dir))!= NULL){
        if (!hasTxtExtension(ent->d_name)){
            continue;
        }
        if (name_count==name_cap){
            int new_cap=(name_cap)==0?64:name_cap*2;
            char**bigger=realloc(names,(size_t)new_cap*sizeof(char*));
            if (bigger==NULL){
                fprintf(stderr,"Error: Out of memory while listing files.\n");
                break;
            }
            names=bigger;
            name_cap=new_cap;
        }
        names[name_count]=malloc(strlen(ent->d_name)+1);
        if (names[name_count]==NULL){
            fprintf(stderr,"Error: Out of memory while listing files.\n");
            break;
        }

        strcpy(names[name_count],ent->d_name);
        name_count++;
    }

    closedir(dir);
    
    if (name_count==0){
        printf("Warning: No .txt files found in '%s'.\n",dirpath);
        free(names);
        return 0;
    }
    
    qsort(names,(size_t)name_count,sizeof(char*),compareNames);

    dir_len=strlen(dirpath);
    sep=(dirpath[dir_len-1]=='/' || dirpath[dir_len-1]=='\\')?"":"/";

    for (i=0;i<name_count;i++){
        char full_path[MAX_PATH_LEN];
        int n;

        if (doc_count>=max_docs){
            printf("Warning: Only the first %d documents were loaded (%d .txt entries found).\n",max_docs,name_count);
            break;
        }
        if (strlen(names[i])>=MAX_FILENAME_LEN){
            fprintf(stderr,"Warning: Skipping '%s' (file name too long).\n",names[i]);
            skipped++;
            continue;
        }
        n=snprintf(full_path,sizeof(full_path),"%s%s%s",dirpath,sep,names[i]);
        if (n<0||(size_t)n>=sizeof(full_path)){
            fprintf(stderr,"Warning: Skipping '%s' (path too long).\n",names[i]);
            skipped++;
            continue;
        }
        if (!isRegularFile(full_path)){
            continue;
        }
        if(processDocument(full_path,&collection[doc_count])==DOC_UNREADABLE){
            skipped++;
            continue;
        }
        collection[doc_count].doc_id=doc_count+1;
        snprintf(collection[doc_count].filename,sizeof(collection[doc_count].filename),"%s",names[i]);
        snprintf(collection[doc_count].filepath,sizeof(collection[doc_count].filepath),"%s",full_path);
        doc_count++;
    }
    for (i=0;i<name_count;i++){
        free(names[i]);
    }
    free(names);
    printf("Loaded %d document(s) from '%s' (%d skipped).\n",doc_count,dirpath,skipped);
    return doc_count;
}
void freeDocuments(Document collection[],int doc_count){
    int i;
    for (i=0;i<doc_count;i++){
        free(collection[i].words);
        collection[i].words=NULL;
        collection[i].word_count=0;
    }
}
Document*findDocumentById(Document collection[],int doc_count,int doc_id){
    if(doc_id<1||doc_id>doc_count){
        return NULL;
    }
    return &collection[doc_id-1];
}

void viewDocument(const char*filepath){
    FILE*file;
    char line[256];
    
    if (filepath==NULL){
        printf("Error: Invalid document\n");
        return;
    }
    file=fopen(filepath,"r");
    if (file==NULL){
        fprintf(stderr,"Error: Cannot open file '%s' to view.\n",filepath);
        return;
    }
    skipBOM(file);

    printf("\n=====================Document:%s=====================\n",filepath);
    while (fgets(line,sizeof(line),file)!=NULL){
        printf("%s",line);
    }
    printf("\n========================================================================\n\n");
    
    fclose(file);
}