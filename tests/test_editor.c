#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/editor.inc"
static const char *available;static int calls;
static int lookup(const char *name,char *out,unsigned cap) {
 calls++;if(!available || strcmp(name,available) || strlen(name)+1>cap)return 0;
 strcpy(out,name);return 1;
}
int main(void) {
 char out[32],longname[261];
 available="EDIT.COM";calls=0;assert(editor_resolve("EDIT.COM",lookup,out,sizeof(out))==1 && !strcmp(out,"EDIT.COM") && calls==1);
 available="VZ.EXE";calls=0;assert(editor_resolve("MISSING.EXE",lookup,out,sizeof(out))==2 && !out[0] && calls==1);
 calls=0;assert(editor_resolve(0,lookup,out,sizeof(out))==1 && calls==1);
 available="VZ.COM";calls=0;assert(editor_resolve("",lookup,out,sizeof(out))==1 && calls==2);
 available=0;calls=0;assert(editor_resolve(0,lookup,out,sizeof(out))==0 && !out[0] && calls==2);
 available="EDIT.COM";assert(editor_resolve("EDIT.COM",lookup,out,4)==2 && !out[0]);
 memset(longname,'A',260);longname[260]=0;calls=0;assert(editor_resolve(longname,lookup,out,sizeof(out))==2 && !calls);
 assert(editor_resolve(0,lookup,out,0)==2);
 puts("editor configuration tests passed");return 0;
}
