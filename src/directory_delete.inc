/* Return success only after every descendant and then the directory are removed. */
static int delete_directory_tree(const char *path,int depth) {
 char name[13],child[PATHLEN]; int isdir,rc;
 if(depth>TREE_DEPTH_LIMIT)return 1;
 for(;;) {
  rc=tree_next(path,name,&isdir);
  if(rc<0)return 1;
  if(!rc)break;
  if(!tree_join(child,path,name))return 1;
  if(isdir) { if(delete_directory_tree(child,depth+1))return 1; }
  else if(tree_remove_file(child))return 1;
 }
 return tree_remove_dir(path)!=0;
}
