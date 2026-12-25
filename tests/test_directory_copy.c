#include <assert.h>
#include <stdio.h>
#include <string.h>
#define PATHLEN 128
#define TREE_DEPTH_LIMIT 16
typedef struct { int next; } CopyIterator;
static int copy_tree_next(CopyIterator *,const char *,int,char *,int *);
static int copy_tree_join(char *,const char *,const char *);
static int copy_tree_mkdir(const char *);
static int copy_tree_file(const char *,const char *);
static int delete_directory_tree(const char *,int);
#include "../src/directory_copy.inc"
static int dirs,files,deletes,fail_mkdir,fail_file,fail_scan,fail_delete,deep;
static int copy_tree_join(char *out,const char *path,const char *name) { if(strlen(path)+strlen(name)+2>PATHLEN)return 0; sprintf(out,"%s\\%s",path,name);return 1; }
static int copy_tree_mkdir(const char *path) { (void)path;dirs++;return fail_mkdir && dirs==fail_mkdir; }
static int copy_tree_file(const char *from,const char *to) { (void)from;(void)to;files++;return fail_file; }
static int delete_directory_tree(const char *path,int depth) { (void)path;(void)depth;deletes++;return fail_delete; }
static int copy_tree_next(CopyIterator *it,const char *path,int first,char *name,int *dir) {
 if(first)it->next=0;
 if(fail_scan)return -1;
 if(deep){if(it->next++)return 0;strcpy(name,"D");*dir=1;return 1;}
 if(!strcmp(path,"C:\\SRC")) { if(it->next==0){strcpy(name,"SUB");*dir=1;it->next++;return 1;} if(it->next==1){strcpy(name,"A.TXT");*dir=0;it->next++;return 1;} }
 if(!strcmp(path,"C:\\SRC\\SUB") && it->next==0){strcpy(name,"B.TXT");*dir=0;it->next++;return 1;}
 return 0;
}
static void reset(void){dirs=files=deletes=fail_mkdir=fail_file=fail_scan=fail_delete=deep=0;}
int main(void){
 assert(tree_absolute_path("C:\\"));assert(tree_absolute_path("c:\\DIR\\FILE.EXT\\"));
 assert(!tree_absolute_path("C:DIR"));assert(!tree_absolute_path("C:\\..\\X"));assert(!tree_absolute_path("C:\\FOO.\\X"));assert(!tree_absolute_path("C:\\FOO\\\\X"));assert(!tree_absolute_path("C:\\123456789"));assert(!tree_absolute_path("C:\\A.LONG"));assert(!tree_absolute_path("C:\\FOO BAR"));assert(!tree_absolute_path("1:\\FOO"));
 assert(tree_same_or_child("C:\\FOO","c:\\foo"));assert(tree_same_or_child("C:\\FOO","c:\\foo\\bar"));assert(!tree_same_or_child("C:\\FOO","C:\\FOOBAR"));assert(!tree_same_or_child("C:\\FOO","D:\\FOO"));
 reset();assert(transfer_directory_tree("C:\\SRC","C:\\DST",0)==0);assert(dirs==2 && files==2 && !deletes);
 reset();assert(transfer_directory_tree("C:\\SRC","C:\\DST",1)==0);assert(dirs==2 && files==2 && deletes==1);
 reset();fail_mkdir=1;assert(transfer_directory_tree("C:\\SRC","C:\\DST",1)==1 && !deletes && !files);
 reset();fail_file=1;assert(transfer_directory_tree("C:\\SRC","C:\\DST",1)==1 && !deletes);
 reset();fail_scan=1;assert(transfer_directory_tree("C:\\SRC","C:\\DST",1)==1 && !deletes);
 reset();fail_delete=1;assert(transfer_directory_tree("C:\\SRC","C:\\DST",1)==2 && deletes==1);
 reset();deep=1;assert(transfer_directory_tree("C:\\SRC","C:\\DST",1)==1 && !deletes);
 reset();{char path[PATHLEN];memset(path,'X',PATHLEN-1);path[PATHLEN-1]=0;assert(transfer_directory_tree("C:\\SRC",path,1)==1 && !deletes);}
 puts("directory copy/move tests passed");return 0;
}
