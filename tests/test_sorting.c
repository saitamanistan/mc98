#include <stdio.h>
#include <string.h>
typedef struct { char name[13]; unsigned char dir, attr; unsigned short date, time; unsigned long size; } Entry;
#include "../src/sort.inc"
static int failures;
static void expect(Entry *entries, int count, int mode, const char *expected[]) {
 int i; sort_entries(entries,count,mode);
 for(i=0;i<count;i++) if(strcmp(entries[i].name,expected[i])) {
  fprintf(stderr,"mode %d index %d: got %s expected %s\n", mode,i,entries[i].name,expected[i]); failures++;
 }
}
int main(void) {
 Entry a[]={{"z.txt",0,0,5,10,10},{"..",1,0,0,0,0},{"B",1,0,0,0,0},{"a.txt",0,0,6,5,5},{"A",1,0,0,0,0},{"b.txt",0,0,5,5,10}};
 const char *name_asc[]={"..","A","B","a.txt","b.txt","z.txt"};
 const char *name_desc[]={"..","B","A","z.txt","b.txt","a.txt"};
 const char *size_asc[]={"..","A","B","a.txt","b.txt","z.txt"};
 const char *size_desc[]={"..","A","B","b.txt","z.txt","a.txt"};
 const char *date_asc[]={"..","A","B","b.txt","z.txt","a.txt"};
 const char *date_desc[]={"..","A","B","a.txt","z.txt","b.txt"};
 expect(a,6,0,name_asc);expect(a,6,1,name_desc);expect(a,6,2,size_asc);expect(a,6,3,size_desc);expect(a,6,4,date_asc);expect(a,6,5,date_desc);
 sort_entries(a,0,0);
 if(sort_menu_step(0,1)!=1 || sort_menu_step(5,1)!=0 || sort_menu_step(0,-1)!=5 || sort_menu_step(3,-1)!=2)failures++;
 if(failures)return 1;
 puts("sorting tests passed");return 0;
}
