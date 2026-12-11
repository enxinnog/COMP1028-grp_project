//Chan Jun Enn 20801736
#include "file_reader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>

//check if a file name ends with ".txt".
//case-insensitive.
static int hasTxtExtension(const char*name){ 
    size_t len = strlen(name);
    const char*ext = ".txt";
    size_t i;

    if(len<5){      //need at least 1 character before ".txt"
        return 0;
    }
    for (i=0;i<4;i++){
        if (tolower((unsigned char)name[len-4+i])!=ext[i]){
            return 0;
        }
    }
    return 1;
}

//check that a path is a normal file
static int isRegularFile(const char*path){
    struct stat st;
    if (stat(path,&st)!=0){
        return 0;
    }
    return S_ISREG(st.st_mode);
}
//qsort comparator for an array of strings.
//sorts file names alphabetically using strcmp.
static int compareNames (const void*a,const void*b){
    return strcmp(*(const char*const*)a,*(const char*const*)b);
}

//skip the UTF-8 "byte order mard" if the file starts with one.
//if no BOM, go back to the start of the file
static void skipBOM(FILE*file){
    unsigned char bom[3];
    if (fread(bom,1,3,file)!=3 || bom[0]!=0xEF || bom[1]!=0xBB || bom[2]!=0xBF){
        rewind(file);
    }
}

//read one .txt file into a Document.
//doc: Document to fill (words,word_count,file_size,status).
//Return DOC_NORMAL,DOC_EMPTY OR DOC_UNREADABLE.
//allocates doc->words with mallow;free it with freeDocuments().
int processDocument(const char*filepath,Document* doc){
    char word[MAX_WORD_LEN];
    FILE*file;
    int c;

//start with empty values, in case we return early
    doc->words=NULL;
    doc->word_count=0;
    doc->truncated_words=0;
    doc->file_size=0;
    doc->status=DOC_EMPTY;
    doc->was_cut=0;
    doc->is_clean=0;

    file = fopen(filepath,"r");
    if (file == NULL){
        fprintf(stderr,"Error: Cannot open file '%s'. Please check if it exists.\n",filepath);
        return DOC_UNREADABLE;
    }

    //file size in bytes: jump to the end and read the position
    if (fseek(file,0,SEEK_END)==0){
        doc->file_size=ftell(file);
    }
    rewind(file);   //back to the start before reading words
    skipBOM(file);
    
    //heap, not stack: 5000 words x 50 chars = 250KB per document.
    //Always MAX_WORDS slots, because the tokenizer writed up to MAX_WORDS words back to this array.
    doc->words=malloc(MAX_WORDS*sizeof*doc->words);
    if (doc->words==NULL){
        fprintf(stderr,"Error: Out of memory for '%s'.\n",filepath);
        fclose(file);
        return DOC_UNREADABLE;
    }

    //read one whitespace-separated word at a time
    while (fscanf(file,"%49s",word)==1){
        c=fgetc(file);  //if the next char is not a space, the word was longer than 49 chars: skip the rest.
        if (c!=EOF && !isspace(c)){ 
            doc->truncated_words++;
            while ((c=fgetc(file))!=EOF && !isspace(c)){
                ;
            }
        }
        //array full: stop reading this file
        if (doc->word_count>=MAX_WORDS){
            doc->was_cut=1; //remember the file was cut
            break;
        }
        strcpy(doc->words[doc->word_count],word);   //fscanf limited it to 49 chars
        doc->word_count++;
    }
    //a read error happened: undo and report
    if (ferror(file)){
        fprintf(stderr,"Error: Failed while reading '%s'.\n",filepath);
        fclose(file);
        free(doc->words);
        doc->words=NULL;
        doc->word_count=0;
        return DOC_UNREADABLE;
    }
    fclose(file);
    //a file with only space also counts as empty
    if (doc->word_count == 0){
        printf("Warning: File '%s' is empty.\n",filepath);
        doc->status=DOC_EMPTY;
    }else{
        doc->status=DOC_NORMAL;
    }
    return doc->status;
}
//check that a path is a folder
static int isDirectory(const char*path){
    struct stat st;
    if(stat(path,&st)!=0){
        return 0;
    }
    return S_ISDIR(st.st_mode);
}

//add one name to the growing list (doubles with realloc when full)
static int addName(char***names, int*count,int*cap,const char*name){
    if(*count==*cap){
        int new_cap=(*cap==0)?64:*cap*2;
        char**bigger=realloc(*names,(size_t)new_cap*sizeof(char*));
        if (bigger==NULL){
            return 0;
        }
        *names=bigger;
        *cap=new_cap;
    }
    (*names)[*count]=malloc(strlen(name)+1);
    if((*names)[*count]==NULL){
        return 0;
    }
    strcpy((*names)[*count],name);
    (*count)++;
    return 1;
}

//collect the .txt files of dirpath/prefix into names[]
//prefix is "" for the folder itself, or "sub/" for a subfolder
static void collectTxtFiles(const char*dirpath,const char*sep,const char*prefix,int depth,char***names,int*count,int*cap){
    char folder[MAX_PATH_LEN];
    DIR*dir;
    struct dirent*ent;
    int n;

    n=snprintf(folder,sizeof(folder),"%s%s%s",dirpath,sep,prefix);
    if(n<0||(size_t)n>=sizeof(folder)){
        return;
    }
    if((dir=opendir(folder))==NULL){
        return;
    }
    while ((ent=readdir(dir))!=NULL){
        char rel[MAX_FILENAME_LEN];     //name relative to dirpath
        char full[MAX_PATH_LEN];        //full path, to check if it is a folder

        //skip "this folder" and "parent folder", or we would loop forever
        if(strcmp(ent->d_name,".")==0||strcmp(ent->d_name,"..")==0){
            continue;
        }
        n=snprintf(rel,sizeof(rel),"%s%s",prefix,ent->d_name);
        if(n<0||(size_t)n>=sizeof(rel)){
            fprintf(stderr,"Warning: Skipping '%s' (file name too long).\n",ent->d_name);
            continue;
        }
        // a .txt file: remember its name
        if(hasTxtExtension(ent->d_name)){
            if(!addName(names,count,cap,rel)){
                fprintf(stderr,"Error: Out of memory while listing files.\n");
                break;
            }
        }
        // not: if it is a folder and we are not too deep, look inside it
        else if (depth<MAX_SUBDIR_DEPTH){
            n=snprintf(full,sizeof(full),"%s%s%s",dirpath,sep,rel);
            if(n>0&&(size_t)n<sizeof(full)&&isDirectory(full)){
                char sub[MAX_FILENAME_LEN];
                n=snprintf(sub,sizeof(sub),"%s/",rel);
                if (n>0&&(size_t)n<sizeof(sub)){
                    collectTxtFiles(dirpath,sep,sub,depth+1,names,count,cap);
                }
            }
        }
    }
    closedir(dir);
}

//load every .txt file in a folder and its subfolders into a collection[]
//in alphabetical order of their path, so the ids are the same on every run
//unreadable files are skipped. Return the number of documents loaded.
int loadDirectory(const char*dirpath, Document collection[],int max_docs){
    DIR*dir;
    char**names=NULL;   //dynamic list of .txt file name
    int name_count=0,name_cap=0;
    int doc_count=0;
    int skipped=0;
    int cut_docs=0; //document that reached MAX_WORDS and were cut off
    int i;
    size_t dir_len;
    const char*sep;
    long total_truncated=0; //shortened long word, all documents

    if (dirpath==NULL || dirpath[0]=='\0'){
        fprintf(stderr,"Error: No directory given.\n");
        return 0;
    }

    if ((dir=opendir(dirpath))==NULL){
        fprintf(stderr,"Error: Could not open directory '%s'\n",dirpath);
        return 0;
    }
    closedir(dir);

    dir_len=strlen(dirpath);    // add "/" between folder and file name
    sep=(dirpath[dir_len-1]=='/'||dirpath[dir_len-1]=='\\')?"":"/";

    //collect the names of all.txt files, also one folder down
    collectTxtFiles(dirpath,sep,"",0,&names,&name_count,&name_cap);

    if(name_count==0){
        printf("Warning: No .txt files found in '%s'.\n",dirpath);
        free(names);
        return 0;
    }
    //sort the name so the document ids are same on every run
    qsort(names,(size_t)name_count,sizeof(char*),compareNames);

    //load each file and give it the next ID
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

        //build "folder/file.txt"
        // if snpritf returns>=buffer size, the path did not fit, so skip the file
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
            skipped++;  //unreadable files get no ID
            continue;
        }
        //IDs only count loaded files
        collection[doc_count].doc_id=doc_count+1;
        snprintf(collection[doc_count].filename,sizeof(collection[doc_count].filename),"%s",names[i]);
        snprintf(collection[doc_count].filepath,sizeof(collection[doc_count].filepath),"%s",full_path);
        doc_count++;
        total_truncated+=collection[doc_count-1].truncated_words;
        
        //this document had more than MAX_WORDS words and was cut off
        if (collection[doc_count-1].was_cut){
            cut_docs++;
        }
    }
    //the name list is no longer needed
    for (i=0;i<name_count;i++){
        free(names[i]);
    }
    free(names);
    printf("Loaded %d document(s) from '%s' (%d skipped, %ld long word(s) shortened, %d document(s) cut at %d words).\n",doc_count,dirpath,skipped,total_truncated,cut_docs,MAX_WORDS);
    return doc_count;
}
//free the word buffer of every loaded document
//call before reloading a collection and before the program exists
void freeDocuments(Document collection[],int doc_count){
    int i;
    for (i=0;i<doc_count;i++){
        free(collection[i].words);
        collection[i].words=NULL;
        collection[i].word_count=0;
    }
}
//return the document with this ID, or NULL if the id out of range
Document*findDocumentById(Document collection[],int doc_count,int doc_id){
    if(doc_id<1||doc_id>doc_count){
        return NULL;
    }
    return &collection[doc_id-1];
}

//print the full original text or a file, line by line
//formatting and puntuation are shown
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
    skipBOM(file);  //do not print the hidden BOM bytes

    printf("\n=====================Document:%s=====================\n",filepath);
    //fgets read up to 255 chars; longer lines are printed in pieces
    while (fgets(line,sizeof(line),file)!=NULL){
        printf("%s",line);
    }
    printf("\n=====================================================================\n\n");
    
    fclose(file);
}

//print only the first max_lines of a file
void previewDocument(const char*filepath,int max_lines){
    FILE*file;
    char line[256];
    int shown=0;

    if(filepath==NULL){
        fprintf(stderr,"Error: no file given.\n");
        return;
    }
    file=fopen(filepath,"r");
    if(file==NULL){
        fprintf(stderr,"Error: cannot open '%s'.\n",filepath);
        return;
    }
    skipBOM(file);

    printf("\n--- Preview: %s (first %d line(s)) ---\n",filepath,max_lines);
    // count a line only when its end '\n' is reached, so long lines are not counted twice
    while(shown<max_lines&&fgets(line,sizeof line,file)!=NULL){
        fputs(line,stdout);
        if(strchr(line,'\n')!=NULL)shown++;
    }
    if(fgetc(file)!=EOF)printf("...(more not shown)\n");
    else if(shown==0) printf("(empty file)\n");
    fclose(file);

}