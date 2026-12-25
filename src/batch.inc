/* Marks and per-item results travel with entries when the panel is sorted. */
typedef struct { int ok, failed; } BatchTotals;
static int batch_toggle(Entry *entry) {
 if(!strcmp(entry->name,".."))return 0;
 entry->marked=!entry->marked;return 1;
}
static int batch_count(const Entry *entries,int count) {
 int i,n=0;for(i=0;i<count;i++)if(entries[i].marked && strcmp(entries[i].name,".."))n++;return n;
}
static int batch_can_run(int marked,int truncated) { return marked>0 && !truncated; }
/* Return the first marked entry for the next page, or count if finished. */
static int batch_next_page(const Entry *entries,int count,int start,int page_size) {
 int i,n=0;
 if(page_size<=0)return count;
 for(i=start;i<count;i++)if(entries[i].marked && strcmp(entries[i].name,"..")){
  if(n==page_size)return i;
  n++;
 }
 return count;
}
static BatchTotals batch_apply(Entry *entries,int count,int (*operation)(Entry *,void *),void *context) {
 BatchTotals total;int i;total.ok=total.failed=0;
 for(i=0;i<count;i++){
  entries[i].batch_result=0;
  if(!entries[i].marked || !strcmp(entries[i].name,".."))continue;
  entries[i].batch_result=(unsigned char)operation(&entries[i],context);
  if(entries[i].batch_result==1)total.ok++;else total.failed++;
 }
 return total;
}
