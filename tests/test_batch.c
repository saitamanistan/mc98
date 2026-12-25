#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct { char name[13]; unsigned char marked,batch_result; } Entry;
#include "../src/batch.inc"
static int calls;
static int operation(Entry *entry,void *context) {
 int *fail=context;calls++;
 if(!strcmp(entry->name,"B"))return *fail?2:1;
 return 1;
}
int main(void) {
 Entry a[]={{"..",0,0},{"A",0,0},{"B",0,0},{"C",0,0}},other[]={{"X",0,0}};
 BatchTotals total;int fail=1,i;Entry many[300];
 memset(many,0,sizeof(many));for(i=0;i<300;i++){strcpy(many[i].name,"X");many[i].marked=1;}
 assert(batch_count(many,300)==300 && batch_can_run(300,0) && !batch_can_run(300,1) && !batch_can_run(0,0));
 assert(batch_next_page(many,300,0,16)==16 && batch_next_page(many,300,288,16)==300);
 many[16].marked=0;assert(batch_next_page(many,300,0,16)==17);
 assert(!batch_toggle(&a[0]) && !a[0].marked);
 assert(batch_count(a,0)==0 && batch_count(a,4)==0);
 assert(batch_toggle(&a[1]) && batch_toggle(&a[2]));
 assert(batch_count(a,4)==2 && batch_count(other,1)==0);
 assert(batch_toggle(&other[0]) && batch_count(other,1)==1);
 total=batch_apply(a,4,operation,&fail);
 assert(total.ok==1 && total.failed==1 && calls==2);
 assert(a[1].batch_result==1 && a[2].batch_result==2 && !a[3].batch_result);
 a[0].marked=1;calls=0;fail=0;total=batch_apply(a,4,operation,&fail);
 assert(total.ok==2 && total.failed==0 && calls==2 && !a[0].batch_result);
 assert(batch_toggle(&a[1]) && batch_count(a,4)==1);
 puts("batch selection tests passed");return 0;
}
