/* Restrict destination spelling so DOS dot components cannot hide an ancestor. */
static int tree_upper(int c) { return c>='a' && c<='z' ? c-'a'+'A' : c; }
static int tree_absolute_path(const char *path) {
 const unsigned char *p=(const unsigned char *)path; int base,ext,dot,c;
 c=tree_upper(*p++);if(c<'A'||c>'Z'||*p++!=':'||*p++!='\\')return 0;
 while(*p) {
  base=ext=dot=0;
  while(*p && *p!='\\') {
   c=*p++;
   if(c=='.'){if(dot || !base)return 0;dot=1;continue;}
   if(c<33 || c>126 || strchr("/:*?\"<>|+,;=[]",c))return 0;
   if(dot){if(++ext>3)return 0;}else if(++base>8)return 0;
  }
  if(!base || (dot && !ext))return 0;
  if(*p=='\\'){p++;if(*p=='\\')return 0;}
 }
 return 1;
}
static int tree_same_or_child(const char *base,const char *path) {
 while(*base && *path && tree_upper((unsigned char)*base)==tree_upper((unsigned char)*path)){base++;path++;}
 return !*base && (!*path || *path=='\\');
}
static int copy_directory_tree(const char *from,const char *to,int depth) {
 CopyIterator iter; char name[13],src[PATHLEN],dst[PATHLEN]; int dir,rc,first=1;
 if(depth>TREE_DEPTH_LIMIT || copy_tree_mkdir(to))return 1;
 for(;;){
  rc=copy_tree_next(&iter,from,first,name,&dir);first=0;
  if(rc<0)return 1;
  if(!rc)break;
  if(!copy_tree_join(src,from,name)||!copy_tree_join(dst,to,name))return 1;
  if(dir){if(copy_directory_tree(src,dst,depth+1))return 1;}
  else if(copy_tree_file(src,dst))return 1;
 }
 return 0;
}
/* 1 means copy incomplete; 2 means copied but source removal incomplete. */
static int transfer_directory_tree(const char *from,const char *to,int move) {
 if(copy_directory_tree(from,to,0))return 1;
 return move && delete_directory_tree(from,0) ? 2 : 0;
}
