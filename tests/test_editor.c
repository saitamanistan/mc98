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
 {
  char joined[16],dir[16];
  const char *p;
  assert(tool_has_separator("C:\\TOOLS\\VZ.COM")==1);
  assert(tool_has_separator("tools/vz.com")==1);
  assert(tool_has_separator("A:VZ.COM")==1);
  assert(tool_has_separator("VZ.COM")==0);
  assert(tool_has_separator(0)==0);

  assert(tool_path_join(joined,sizeof(joined),"","VZ.COM") && !strcmp(joined,"VZ.COM"));
  assert(tool_path_join(joined,sizeof(joined),"A:\\","VZ.COM") && !strcmp(joined,"A:\\VZ.COM"));
  assert(tool_path_join(joined,sizeof(joined),"A:\\DOS","VZ.COM") && !strcmp(joined,"A:\\DOS\\VZ.COM"));
  assert(!tool_path_join(joined,6,"A:\\DOS","VZ.COM"));
  assert(!tool_path_join(joined,sizeof(joined),"A:\\DOS",""));

  p=" ; A:\\DOS ; ; C:\\UTIL\\ ; ";
  assert(tool_next_path_dir(&p,dir,sizeof(dir)) && !strcmp(dir,"A:\\DOS"));
  assert(tool_next_path_dir(&p,dir,sizeof(dir)) && !strcmp(dir,"C:\\UTIL\\"));
  assert(!tool_next_path_dir(&p,dir,sizeof(dir)));
  p="";
  assert(!tool_next_path_dir(&p,dir,sizeof(dir)));
  assert(!tool_next_path_dir(0,dir,sizeof(dir)));
  p="A:\\VERY\\LONG\\DIRECTORY\\NAME";
  assert(!tool_next_path_dir(&p,dir,8));
 }
 puts("editor configuration tests passed");return 0;
}
