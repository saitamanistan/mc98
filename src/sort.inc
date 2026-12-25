/* Parent and directories remain ahead of files in every sort mode. */
static int sort_name(const char *a,const char *b) {
 unsigned char x,y;
 do {
  x=(unsigned char)*a++; y=(unsigned char)*b++;
  if(x>='A' && x<='Z')x=(unsigned char)(x+32);
  if(y>='A' && y<='Z')y=(unsigned char)(y+32);
  if(x!=y)return x<y?-1:1;
 } while(x);
 return 0;
}
static int sort_compare(const Entry *a,const Entry *b,int mode) {
 int c=0, descending=mode&1;
 if(!strcmp(a->name,".."))return strcmp(b->name,"..")?-1:0;
 if(!strcmp(b->name,".."))return 1;
 if(a->dir!=b->dir)return a->dir?-1:1;
 if(!a->dir && mode>=2 && mode<=3 && a->size!=b->size)c=a->size<b->size?-1:1;
 else if(!a->dir && mode>=4 && (a->date!=b->date || a->time!=b->time)) {
  if(a->date!=b->date)c=a->date<b->date?-1:1;
  else c=a->time<b->time?-1:1;
 }
 if(c)return descending?-c:c;
 c=sort_name(a->name,b->name);
 return mode==1?-c:c;
}
static void sort_entries(Entry *entries,int count,int mode) {
 int i,j; Entry entry;
 for(i=1;i<count;i++){
  entry=entries[i]; j=i;
  while(j>0 && sort_compare(&entry,&entries[j-1],mode)<0){entries[j]=entries[j-1];j--;}
  entries[j]=entry;
 }
}
static int sort_menu_step(int current,int delta) {
 int next=current+delta;
 if(next<0)return 5;
 if(next>=6)return 0;
 return next;
}
