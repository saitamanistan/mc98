#include <assert.h>
#include <stdio.h>
#include <string.h>
#define PATHLEN 128
#define TREE_DEPTH_LIMIT 16
static int tree_next(const char *, char *, int *);
static int tree_join(char *, const char *, const char *);
static int tree_remove_file(const char *);
static int tree_remove_dir(const char *);
#include "../src/directory_delete.inc"
struct node { const char *path; int dir, live; };
static struct node nodes[] = {{"R",1,1},{"R/A",1,1},{"R/A/X",0,1},{"R/B",0,1}};
static const char *fail_at; static int operations, deep, fail_dir;
static int tree_join(char *out,const char *base,const char *name) {
 if(strlen(base)+strlen(name)+2>PATHLEN)return 0;
 sprintf(out,"%s/%s",base,name);return 1;
}
static int tree_next(const char *path,char *name,int *isdir) {
 unsigned i; size_t n=strlen(path);
 if(fail_at && !strcmp(path,fail_at))return -1;
 if(deep){strcpy(name,"A");*isdir=1;return 1;}
 for(i=1;i<sizeof(nodes)/sizeof(nodes[0]);i++) {
  const char *p=nodes[i].path;
  if(nodes[i].live && !strncmp(p,path,n) && p[n]=='/' && !strchr(p+n+1,'/')) {
   strcpy(name,p+n+1);*isdir=nodes[i].dir;return 1;
  }
 }
 return 0;
}
static int delete_node(const char *path,int isdir) {
 unsigned i; operations++;
 if((fail_at && !strcmp(path,fail_at)) || (isdir && fail_dir))return 1;
 for(i=0;i<sizeof(nodes)/sizeof(nodes[0]);i++)if(!strcmp(nodes[i].path,path) && nodes[i].dir==isdir){nodes[i].live=0;return 0;}
 return 1;
}
static int tree_remove_file(const char *path) { return delete_node(path,0); }
static int tree_remove_dir(const char *path) { return delete_node(path,1); }
static void reset(void) { unsigned i;for(i=0;i<sizeof(nodes)/sizeof(nodes[0]);i++)nodes[i].live=1; operations=deep=fail_dir=0;fail_at=0; }
int main(void) {
 reset();assert(delete_directory_tree("R",0)==0);assert(operations==4);assert(!nodes[0].live && !nodes[3].live);
 reset();fail_at="R/A/X";assert(delete_directory_tree("R",0)!=0);assert(nodes[0].live && nodes[1].live && nodes[2].live && nodes[3].live);
 reset();fail_at="R/A";assert(delete_directory_tree("R",0)!=0);assert(nodes[0].live && nodes[3].live && operations==0);
 reset();fail_at="R/B";assert(delete_directory_tree("R",0)!=0);assert(nodes[0].live && !nodes[1].live && !nodes[2].live && nodes[3].live);
 reset();fail_dir=1;assert(delete_directory_tree("R",0)!=0);assert(nodes[0].live && nodes[1].live && !nodes[2].live && nodes[3].live);
 reset(); { char longpath[PATHLEN];memset(longpath,'X',PATHLEN-1);longpath[PATHLEN-1]=0;deep=1;assert(delete_directory_tree(longpath,0)!=0);assert(operations==0); }
 reset();deep=1;assert(delete_directory_tree("R",0)!=0);assert(operations==0);
 reset();assert(delete_directory_tree("R",TREE_DEPTH_LIMIT+1)!=0);assert(operations==0);
 puts("directory delete tests passed");return 0;
}
