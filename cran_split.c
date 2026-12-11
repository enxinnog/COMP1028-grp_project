#include <stdio.h>
#include <string.h>
#define TAG_LEN 32

//read the tag name after '<' up to '>'
//longer names are cut to tag[] never overflows
static void readTag(FILE*in, char tag[]){
    int c,len=0;
    while((c=fgetc(in))!=EOF&&c!='>'){
        if(len<TAG_LEN-1) tag[len++]=(char)c;
    }
    tag[len]='\0';
}

int main(int argc, char*argv[]){
    //use the file and folder from the command line, or the default ones
    const char*input=(argc>1)?argv[1]:"cranfield_raw/cran.all.1400.xml";
    const char*outdir=(argc>2)?argv[2]:"cranfield";

    FILE*in=fopen(input,"r");
    if(in==NULL){
        fprintf(stderr,"Error: cannot open '%s'\n",input);
        return 1;
    }

    FILE*out=NULL;      //file of the current document, NULL between document
    char tag[TAG_LEN];
    char path[512];
    int c, count=0;
    int keep=0;

    //read the XML one character at a time
    while((c=fgetc(in))!=EOF){
        if(c=='<'){
            readTag(in,tag);
            //<docno>: a new document starts, open cran_NNNN.txt
            if(strcmp(tag,"docno")==0){
                if(out!=NULL)fclose(out);
                out=NULL;
                keep=0;
                int id=0;
                if(fscanf(in,"%d",&id)!=1){
                    fprintf(stderr,"Warning:bad <docno> skipped\n");
                    continue;
                }
                snprintf(path,sizeof path,"%s/cran_%04d.txt",outdir,id);
                out=fopen(path,"w");
                if(out==NULL){
                    fprintf(stderr,"Error: cannot create '%s' (does the folder exist)\n",path);
                    fclose(in);
                    return 1;
                }
                count++;
            }
            // <text>: start copying characters
            else if(strcmp(tag,"text")==0){
                keep=1;
            }
            //<text>: stop copying
            else if(strcmp(tag,"/text")==0){
                keep=0;
                if(out!=NULL) fputc('\n',out);
            }
            //</doc>: the document is finished, close its file
            else if(strcmp(tag,"/doc")==0){
                if(out!=NULL)fclose(out);
                out=NULL;
                keep=0;
            }

        }
        //normal character inside <text>: copy it to the current file
        else if(keep&&out!=NULL){
            fputc(c,out);
        }
    }
    if(out!=NULL)fclose(out);
    fclose(in);
    printf("Split %d document(s) from '%s' into '%s'.\n",count,input,outdir);
    return 0;
}
