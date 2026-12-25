#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/rename.inc"
static int present, moved, failure;
static int exists(const char *p) { assert(!strcmp(p,"target")); return present; }
static int move_file(const char *a,const char *b) { assert(!strcmp(a,"source") && !strcmp(b,"target")); ++moved; return failure; }
static int check(const char *name) { return rename_checked("OLD.TXT",name,"source","target",exists,move_file); }
int main(void) {
 const char *bad[]={"", ".", "..", "NINECHARS.TXT", "A.LONG", "A.", ".A", "A.B.C", "A/B", "A B", "CON.TXT", "com1", "LPT9.X", "x:y"};
 unsigned i;
 assert(rename_find_result(0)==1 && rename_find_result(2)==0 && rename_find_result(18)==0 && rename_find_result(3)==-1 && rename_find_result(5)==-1);
 for(i=0;i<sizeof(bad)/sizeof(bad[0]);i++){ assert(check(bad[i])==1); assert(moved==0); }
 assert(check("old.txt")==2 && !moved);
 present=1; assert(check("NEW.TXT")==3 && !moved);
 present=-1; assert(check("NEW.TXT")==4 && !moved);
 present=0; failure=1; assert(check("NEW.TXT")==5 && moved==1);
 failure=0; assert(check("12345678.ABC")==0 && moved==2);
 assert(check("FILE")==0 && moved==3);
 puts("rename policy tests passed"); return 0;
}
