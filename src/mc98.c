#include <dos.h>
#include <direct.h>
#include <conio.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#include <process.h>
#include <errno.h>
#define LIMIT 300
#define ROWS 16
#define PATHLEN 128
#define DIRBIT 0x10
#define SCREEN ((volatile unsigned short far *)MK_FP(0xA000,0))
#define ATTR ((volatile unsigned short far *)MK_FP(0xA200,0))
typedef struct { char name[13]; unsigned char dir, attr, marked, batch_result; unsigned short date, time; unsigned long size; } Entry;
typedef struct { char path[PATHLEN]; Entry e[LIMIT]; int count, pos, top, truncated, sort_mode; } Panel;
#include "sort.inc"
#include "text_cells.inc"
#include "menu.inc"
#include "batch.inc"
static Panel p[2], swap_panel; static int active, single_panel; static char status[80];
static int color_scheme;
static unsigned short saved_screen[2000], saved_attributes[2000];
#include "screen_state.inc"
static char lha_tool[260],rar_tool[260],editor_tool[260];
static int editor_state;
#include "config.inc"
static Mc98Config app_cfg;
#include "editor.inc"
static int tool_file_exists(const char *path) {
 struct find_t f;
 return _dos_findfirst(path,_A_NORMAL|_A_RDONLY|_A_HIDDEN|_A_SYSTEM|_A_ARCH,&f)==0;
}
static int editor_find(const char *name,char *out,unsigned cap) {
 char found[260];
 if(!name || !*name || strlen(name)+1>cap)return 0;
 if(tool_has_separator(name)){
  if(!tool_file_exists(name))return 0;
  strcpy(out,name);return 1;
 }
 found[0]=0;_searchenv(name,"PATH",found);
 if(!found[0] || strlen(found)+1>cap)return 0;
 strcpy(out,found);return 1;
}
static int tool_dir_seen(const char seen[][128],int count,const char *dir) {
 int i;
 for(i=0;i<count;i++)if(!stricmp(seen[i],dir))return 1;
 return 0;
}
static void tool_probe_dir(const char *dir,const char *exe,const char *com,char *out_exe,char *out_com) {
 static char cand[260];
 if(!*out_exe){
  if(tool_path_join(cand,sizeof(cand),dir,exe) && tool_file_exists(cand))strcpy(out_exe,cand);
 }
 if(!*out_exe && !*out_com){
  if(tool_path_join(cand,sizeof(cand),dir,com) && tool_file_exists(cand))strcpy(out_com,cand);
 }
}
static void tools_refresh(void) {
 const char *ed=getenv("MC98_EDITOR");
 const char *path_env;
 static char seen[16][128];
 static char lha_com[260],rar_com[260],ed_com[260];
 static char dir[128];
 int seen_count=0,need_lha=1,need_rar=1,need_ed=1;
 if(!ed || !*ed)ed=app_cfg.editor[0]?app_cfg.editor:0;
 lha_tool[0]=rar_tool[0]=editor_tool[0]=0;
 lha_com[0]=rar_com[0]=ed_com[0]=0;
 if(app_cfg.lha[0] && editor_find(app_cfg.lha,lha_tool,sizeof(lha_tool)))need_lha=0;
 if(app_cfg.rar[0] && editor_find(app_cfg.rar,rar_tool,sizeof(rar_tool)))need_rar=0;
 if(ed){
  editor_state=editor_resolve(ed,editor_find,editor_tool,sizeof(editor_tool));
  need_ed=0;
 } else {
  editor_state=0;
 }
 if(!need_lha && !need_rar && !need_ed)return;
 /* Single-pass scan: current directory first, then unique PATH entries. */
 if(need_lha)tool_probe_dir("","LHA.EXE","LHA.COM",lha_tool,lha_com);
 if(need_rar)tool_probe_dir("","RAR.EXE","RAR.COM",rar_tool,rar_com);
 if(need_ed)tool_probe_dir("","VZ.EXE","VZ.COM",editor_tool,ed_com);
 path_env=getenv("PATH");
 while(path_env && *path_env){
  if((!need_lha || lha_tool[0]) && (!need_rar || rar_tool[0]) && (!need_ed || editor_tool[0]))break;
  if(!tool_next_path_dir(&path_env,dir,sizeof(dir)))continue;
  if(!strcmp(dir,"."))continue;
  if(seen_count<16){
   if(tool_dir_seen(seen,seen_count,dir))continue;
   strcpy(seen[seen_count++],dir);
  }
  if(need_lha && !lha_tool[0])tool_probe_dir(dir,"LHA.EXE","LHA.COM",lha_tool,lha_com);
  if(need_rar && !rar_tool[0])tool_probe_dir(dir,"RAR.EXE","RAR.COM",rar_tool,rar_com);
  if(need_ed && !editor_tool[0])tool_probe_dir(dir,"VZ.EXE","VZ.COM",editor_tool,ed_com);
 }
 if(need_lha && !lha_tool[0] && lha_com[0])strcpy(lha_tool,lha_com);
 if(need_rar && !rar_tool[0] && rar_com[0])strcpy(rar_tool,rar_com);
 if(need_ed){
  if(!editor_tool[0] && ed_com[0])strcpy(editor_tool,ed_com);
  editor_state=editor_tool[0]?1:0;
 }
}
#include "archive.inc"
static int archive_kind(const char *name) { return archive_name_kind(name); }
static int selected_archive(void) { Panel *a=&p[active]; int t; if(!a->count || a->e[a->pos].dir)return 0; t=archive_kind(a->e[a->pos].name); return (t==1 && *lha_tool)||(t==2 && *rar_tool); }

static void put(int x,int y,const char *s,int n,int selected) {
 int i=0,consumed,k; unsigned short left,right; unsigned char attr=selected?ui_select_attr(color_scheme):0xE1;
 while(i<n){k=y*80+x+i;consumed=text_cell_next((const unsigned char *)s,n-i,&left,&right);
  SCREEN[k]=left;ATTR[k]=attr;if(consumed)s+=consumed;i++;
  if(consumed==2){SCREEN[k+1]=right;ATTR[k+1]=attr;i++;}
 }
}
static void line(int y,const char *s) { put(0,y,s,80,0); }
static void color(int x,int y,int n,unsigned char a) { int i; for(i=0;i<n;i++)ATTR[y*80+x+i]=a; }
static void cursor_hide(void) { union REGS in,out; in.x.ax=0x1200; int86(0x18,&in,&out); }
static void cursor_show(void) { union REGS in,out; in.x.ax=0x1100; int86(0x18,&in,&out); }
static void cursor_move(int x,int y) { union REGS in,out; in.x.ax=0x1300; in.x.dx=cursor_offset(x,y); int86(0x18,&in,&out); }
static int shift_state;
static void functionbar(int shifted) { static const char *normal[10]={"1 Help","2 Rfrsh","3 View","4 Edit","5 Copy","6 Move","7 MkDir","8 Del","9 Menu","10 Quit"}; const char *alt[10]={"S1 Top","S2 End","S3 PgUp","S4 PgDn","S5 View","","","","","S10 Quit"}; int i; if(selected_archive()){alt[5]="S6 Xtr";alt[8]="S9 List";} if(*lha_tool||*rar_tool)alt[6]="S7 Pack"; if(*editor_tool)alt[7]="S8 Edit"; for(i=0;i<10;i++){put(i*8,24,shifted?alt[i]:normal[i],8,1); color(i*8,24,1,0xE5);} }
static int keyread(void) { union REGS in,out; int shift=-1; for(;;) { in.x.ax=0x0200; int86(0x18,&in,&out); shift_state=out.h.al&1; if(shift!=shift_state){shift=shift_state;functionbar(shift);} in.x.ax=0x0100; in.x.bx=0; int86(0x18,&in,&out); if(out.h.bh)break; } in.x.ax=0; int86(0x18,&in,&out); if(out.h.ah>=0x82 && out.h.ah<=0x8b)return 0x300+out.h.ah-0x82; if(out.h.ah>=0x62 && out.h.ah<=0x6b)return (shift_state?0x300:0x162)+out.h.ah-0x62; if(out.h.ah==0x36 || out.h.ah==0x37 || out.h.ah==0x3b || out.h.ah==0x3c)return 0x200+out.h.ah; if(out.h.ah==0x3a)return 'k'; if(out.h.ah==0x3d)return 'j'; return out.h.al; }
static void frame(int x,int width,int selected) { int i; unsigned char a=ui_frame_attr(selected); for(i=0;i<width;i++){int top=2*80+x+i,bottom=21*80+x+i; SCREEN[top]=i==0?0x9C:(i==width-1?0x9D:0x95); SCREEN[bottom]=i==0?0x9E:(i==width-1?0x9F:0x95); ATTR[top]=ATTR[bottom]=a;} for(i=3;i<21;i++){int left=i*80+x,right=left+width-1; SCREEN[left]=SCREEN[right]=0x96; ATTR[left]=ATTR[right]=a;} }
static int pathjoin(char *out,const char *base,const char *name) { int n=strlen(base); if(n+strlen(name)+2>=PATHLEN) return 0; strcpy(out,base); if(n && !dos_ends_with_separator(out)) strcat(out,"\\"); strcat(out,name); return 1; }
static void load(Panel *a) { struct find_t f; char pat[PATHLEN]; unsigned rc; a->count=a->pos=a->top=a->truncated=0; { int n=strlen(a->path); while(n>3 && dos_ends_with_separator(a->path)){a->path[--n]=0;} if(n>3){strcpy(a->e[0].name,".."); a->e[0].dir=1; a->e[0].marked=a->e[0].batch_result=0; a->e[0].size=0; a->e[0].attr=0; a->e[0].date=a->e[0].time=0; a->count=1;} } if(!pathjoin(pat,a->path,"*.*")) { strcpy(status,"Path too long"); return; } rc=_dos_findfirst(pat,_A_NORMAL|_A_RDONLY|_A_HIDDEN|_A_SYSTEM|_A_SUBDIR|_A_ARCH,&f); while(!rc) { if(strcmp(f.name,".") && strcmp(f.name,"..")) { if(a->count==LIMIT) {a->truncated=1; break;} strcpy(a->e[a->count].name,f.name); a->e[a->count].dir=(f.attrib & DIRBIT)!=0; a->e[a->count].marked=a->e[a->count].batch_result=0; a->e[a->count].size=f.size; a->e[a->count].attr=f.attrib; a->e[a->count].date=f.wr_date; a->e[a->count].time=f.wr_time; a->count++; } rc=_dos_findnext(&f); } sort_entries(a->e,a->count,a->sort_mode); }
static void draw(void) {
 int i,j,x,width,first,last; char buf[80];
 line(0," Left    File    Command    Options    Right            PC-9800 FILE MANAGER");
 color(0,0,80,0xA5); first=single_panel?active:0; last=single_panel?active+1:2;
 for(j=first;j<last;j++){
  Panel *a=&p[j]; x=single_panel?0:j*40; width=single_panel?80:40;
  put(x,1,a->path,width,0); color(x,1,width,ui_frame_attr(j==active)); frame(x,width,j==active);
  put(x+1,3,single_panel?" Name                 Size        Date        Time     Attributes":" Name                    Size",width-2,0);
  color(x+1,3,width-2,ui_frame_attr(j==active));
  SCREEN[3*80+x+(single_panel?15:19)]=0x96; ATTR[3*80+x+(single_panel?15:19)]=0x21;
  for(i=0;i<width-2;i++){int k=4*80+x+1+i;SCREEN[k]=0x95;ATTR[k]=0x21;}
  SCREEN[4*80+x]=0x92; SCREEN[4*80+x+width-1]=0x93;
  for(i=0;i<ROWS;i++){
   int n=a->top+i; buf[0]=0;
   if(n<a->count){ Entry *e=&a->e[n];
    if(single_panel && strcmp(e->name,"..")){
     char size[12];
     if(e->dir)strcpy(size,"<DIR>"); else sprintf(size,"%lu",e->size);
     sprintf(buf," %-12s %12s   %04u-%02u-%02u  %02u:%02u     %c%c%c%c",e->name,size,
       1980+(e->date>>9), (e->date>>5)&15, e->date&31, e->time>>11,(e->time>>5)&63,
       e->attr&_A_RDONLY?'R':'-',e->attr&_A_HIDDEN?'H':'-',e->attr&_A_SYSTEM?'S':'-',e->attr&_A_ARCH?'A':'-');
    } else if(e->dir)sprintf(buf," %-12s            <DIR>",e->name);
    else sprintf(buf," %-12s       %10lu",e->name,e->size);
    if(e->marked)buf[0]='*';
   }
   put(x+1,5+i,buf,width-2,j==active && n==a->pos && n<a->count);
   if(n<a->count && !(j==active && n==a->pos))color(x+1,5+i,width-2,ui_entry_attr(0,a->e[n].marked,a->e[n].dir,color_scheme));
   { int col=x+(single_panel?15:19), k=(5+i)*80+col; SCREEN[k]=0x96; if(!(j==active && n==a->pos && n<a->count))ATTR[k]=0x21; }
  }
 }
 line(22,status); color(0,22,80,ui_status_attr(status));
 if(p[0].truncated || p[1].truncated){line(23,"WARNING: list limited to 300 entries; batch disabled for truncated panel");color(0,23,80,0xC1);}
 else {sprintf(buf,"SPACE: mark  L:%d R:%d  F9: menu  V: drives  G: path  S: sort",batch_count(p[0].e,p[0].count),batch_count(p[1].e,p[1].count));line(23,buf);}
 functionbar(shift_state);
}
static int ask(const char *s) { int c; strncpy(status,s,79);status[79]=0;draw(); c=keyread(); return confirm_yes(c); }
static void help_screen(void) {
 int i; for(i=0;i<25;i++)line(i,"");
 line(1,"MC98 HELP");
 line(3,"UP/DOWN or J/K: select    TAB: switch panel    ENTER: open/view");
 line(4,"F1 Help  F2 Refresh  F3 View  F4 Edit  G Path  U/Backspace Up");
 line(5,"F5 Copy  F6 Move  F7 Make directory  F8 Delete  F9 Menu");
 line(6,"SPACE: mark  V: drives  S: sort  F10/Q/ESC: quit  T: color");
 line(8,"SHIFT F1-F4: top/end/page    SHIFT F5: viewer");
 line(9,"SHIFT F6-F9: external archive and editor tools when available");
 line(11,"Viewer: UP/DOWN scroll, SPACE/B page, / search, N next, Q exit");
 line(23,"Press any key to return"); keyread();
}
static void popup_frame(int px,int py,int pw,int ph,const char *title) {
 int r,k,tlen=(int)strlen(title),tx;
 for(k=0;k<pw;k++){
  SCREEN[py*80+px+k]=(k==0)?0x9C:((k==pw-1)?0x9D:0x95); ATTR[py*80+px+k]=0xA1;
  SCREEN[(py+ph-1)*80+px+k]=(k==0)?0x9E:((k==pw-1)?0x9F:0x95); ATTR[(py+ph-1)*80+px+k]=0xA1;
 }
 for(r=py+1;r<py+ph-1;r++){
  SCREEN[r*80+px]=0x96; ATTR[r*80+px]=0xA1;
  SCREEN[r*80+px+pw-1]=0x96; ATTR[r*80+px+pw-1]=0xA1;
  put(px+1,r,"",pw-2,0);
 }
 if(tlen>0 && tlen+2<=pw){
  tx=px+(pw-tlen)/2;
  put(tx,py,title,tlen,0);
  color(tx,py,tlen,0xC5);
 }
}
/* Edit the destination directory in a bordered popup over the panels. */
static int destination(char *path,const char *initial) {
 int c,n,px=6,py=9,pw=68,view_start; char show[65]; strcpy(path,initial); n=(int)strlen(path);
 strcpy(status,"Destination: ENTER to continue, ESC to cancel"); draw();
 popup_frame(px,py,pw,5," Destination directory ");
 put(px+2,py+1,"Enter full path (ESC cancels):",pw-4,0);
 color(px+2,py+1,pw-4,0xA1);
 cursor_show();
 for(;;){
  view_start=n>62?n-62:0;
  strcpy(show,path+view_start);
  put(px+2,py+2,show,64,0);
  color(px+2,py+2,64,0xE1);
  cursor_move(px+2+(n-view_start),py+2);
  c=keyread();
  if(c==27){cursor_hide();return 0;}
  if(c==13)break;
  if(c==8){if(n>0)path[--n]=0;}
  else if(c>=32 && c<127 && n<PATHLEN-1){path[n++]=(char)c;path[n]=0;}
 }
 cursor_hide();
 if(n<3 || path[1]!=':' || path[2]!='\\'){strcpy(status,"Use a full destination path");return 0;}
 return 1;
}
static int confirm_dest_popup(const char *prompt,const char *dest) {
 int px=6,py=9,pw=68,answer,start;
 draw();
 popup_frame(px,py,pw,5," Confirm ");
 put(px+2,py+1,prompt,pw-4,0);
 color(px+2,py+1,pw-4,0xC1);
 start=(int)strlen(dest)>64?(int)strlen(dest)-64:0;
 put(px+2,py+2,dest+start,64,0);
 color(px+2,py+2,64,0xE1);
 line(23,"Y: confirm    N / ESC: cancel");
 color(0,23,80,0xE1);
 answer=keyread();
 return confirm_yes(answer);
}
static void up(Panel *a) { int n=strlen(a->path); char *s; while(n>3 && dos_ends_with_separator(a->path)) a->path[--n]=0; s=(char *)dos_last_separator(a->path); if(s && s>a->path+2) *s=0; else if(s) s[1]=0; load(a); }
#include "file_copy.inc"
static CopyResult last_copy_error;
static int file_open_source(const char *path,void *context) { (void)context;return open(path,O_RDONLY|O_BINARY); }
static int file_create_dest(const char *path,void *context) { (void)context;return open(path,O_WRONLY|O_CREAT|O_EXCL|O_BINARY,S_IREAD|S_IWRITE); }
static int file_read_data(int fd,char *data,int size,void *context) { (void)context;return read(fd,data,size); }
static int file_write_data(int fd,const char *data,int size,void *context) { (void)context;return write(fd,data,size); }
static int file_close(int fd,void *context) { (void)context;return close(fd); }
static int file_remove(const char *path,void *context) { (void)context;return remove(path); }
static int copyfile(const char *from,const char *to) {
 CopyOps ops;char *buffer=malloc(8192);
 if(!buffer){last_copy_error.stage=6;last_copy_error.error=ENOMEM;last_copy_error.cleanup=0;return 0;}
 ops.open_source=file_open_source;ops.create_dest=file_create_dest;ops.read_data=file_read_data;ops.write_data=file_write_data;ops.close_file=file_close;ops.remove_dest=file_remove;ops.context=0;
 last_copy_error=copy_stream(from,to,buffer,8192,&ops);free(buffer);return last_copy_error.stage==0;
}
static void copy_failure_message(int tree) {
 static const char *stages[]={"","source open","target create","read","write","close","memory"};
 const char *suffix=tree?"; partial tree may remain":last_copy_error.cleanup==1?"; partial file removed":last_copy_error.cleanup==2?"; partial file may remain":"";
 int stage=last_copy_error.stage;
 if(stage<1 || stage>6){strcpy(status,"Copy failed; partial tree may remain");return;}
 sprintf(status,"Copy %s: %s%s",stages[stage],copy_error_text(last_copy_error.error),suffix);
}
#define TREE_DEPTH_LIMIT 16
static int tree_join(char *out,const char *base,const char *name) { return pathjoin(out,base,name); }
static int tree_remove_file(const char *path) { return remove(path); }
static int tree_remove_dir(const char *path) { return rmdir(path); }
/* Restart the search after each removal, so mutations never invalidate a cursor. */
static int tree_next(const char *path,char *name,int *isdir) {
 struct find_t f; char pat[PATHLEN]; unsigned rc;
 if(!pathjoin(pat,path,"*.*"))return -1;
 rc=_dos_findfirst(pat,_A_NORMAL|_A_RDONLY|_A_HIDDEN|_A_SYSTEM|_A_SUBDIR|_A_ARCH,&f);
 while(!rc) {
  if(strcmp(f.name,".") && strcmp(f.name,"..")) { strcpy(name,f.name); *isdir=(f.attrib & DIRBIT)!=0; return 1; }
  rc=_dos_findnext(&f);
 }
 return (rc==2 || rc==18)?0:-1;
}
#include "directory_delete.inc"
typedef struct { struct find_t found; } CopyIterator;
static int copy_tree_join(char *out,const char *base,const char *name) { return pathjoin(out,base,name); }
static int copy_tree_mkdir(const char *path) { return mkdir(path); }
static int copy_tree_file(const char *from,const char *to) { return !copyfile(from,to); }
static int copy_tree_next(CopyIterator *it,const char *path,int first,char *name,int *isdir) {
 char pat[PATHLEN]; unsigned rc;
 if(first){if(!pathjoin(pat,path,"*.*"))return -1; rc=_dos_findfirst(pat,_A_NORMAL|_A_RDONLY|_A_HIDDEN|_A_SYSTEM|_A_SUBDIR|_A_ARCH,&it->found);}
 else rc=_dos_findnext(&it->found);
 while(!rc) {
  if(strcmp(it->found.name,".") && strcmp(it->found.name,"..")){strcpy(name,it->found.name);*isdir=(it->found.attrib & DIRBIT)!=0;return 1;}
  rc=_dos_findnext(&it->found);
 }
 return (rc==2 || rc==18)?0:-1;
}
#include "directory_copy.inc"
typedef struct { Panel *source; const char *destination; int key; } BatchContext;
/* 1 success; 2 general failure; 3 copied but source deletion failed. */
static int batch_operation(Entry *entry,void *opaque) {
 BatchContext *ctx=(BatchContext *)opaque; char from[PATHLEN],to[PATHLEN]; int rc;
 if(!pathjoin(from,ctx->source->path,entry->name))return 2;
 if(ctx->key=='d')return (entry->dir ? delete_directory_tree(from,0) : remove(from)) ? 2 : 1;
 if(!pathjoin(to,ctx->destination,entry->name))return 2;
 if(!stricmp(from,to) || (entry->dir && tree_same_or_child(from,to)))return 2;
 if(entry->dir){rc=transfer_directory_tree(from,to,ctx->key=='m');return rc==0?1:rc==2?3:2;}
 if(!copyfile(from,to))return 2;
 if(ctx->key=='m' && remove(from))return 3;
 return 1;
}
static void batch_results(Panel *a,BatchTotals totals) {
 int i=0,row,c,px=10,py=3,pw=60,ph=19;char buf[58];
 do {
  int next=batch_next_page(a->e,a->count,i,14),at=i;
  draw();
  popup_frame(px,py,pw,ph," Batch results ");
  sprintf(buf,"%d succeeded, %d failed",totals.ok,totals.failed);
  put(px+2,py+1,buf,pw-4,0);
  color(px+2,py+1,pw-4,totals.failed?0xC1:0xA1);
  row=py+3;
  while(at<next && row<py+ph-2){
   Entry *e=&a->e[at++];if(!e->marked || !strcmp(e->name,".."))continue;
   sprintf(buf,"%-12s  %s",e->name,e->batch_result==1?"OK":e->batch_result==3?"COPIED; SRC DEL FAIL":"FAILED; PARTIAL?");
   put(px+2,row,buf,pw-4,0);
   color(px+2,row,pw-4,e->batch_result==1?0xE1:0xC1);
   row++;
  }
  put(px+2,py+ph-2,next<a->count?"ENTER/SPACE: next  Q/ESC: close":"ENTER/Q/ESC: close",pw-4,0);
  color(px+2,py+ph-2,pw-4,0xA1);
  c=keyread();if(c==27 || c=='q' || c=='Q' || (next>=a->count && (c==13 || c==' ')))break;
  if(next<a->count && (c==13 || c==' '))i=next;
 } while(1);
}
static void batch_action(int key,Panel *a,Panel *b) {
 char dest[PATHLEN],prompt[80];int i,count=batch_count(a->e,a->count);BatchContext ctx;BatchTotals totals;
 if(!batch_can_run(count,a->truncated)){strcpy(status,"Batch disabled: directory list is incomplete");return;}
 if(key!='d'){
  if(!destination(dest,b->path))return;
  for(i=0;i<a->count;i++)if(a->e[i].marked && a->e[i].dir && !tree_absolute_path(dest)){strcpy(status,"Directory destination must be an absolute 8.3 path");return;}
 }
 if(key=='d')sprintf(prompt,"Delete %d marked entries and their contents? Y/N",count);
 else sprintf(prompt,"%s %d marked entries? Y/N",key=='c'?"Copy":"Move",count);
 if(key=='d'){if(!ask(prompt))return;}
 else if(!confirm_dest_popup(prompt,dest))return;
 ctx.source=a;ctx.destination=key=='d'?0:dest;ctx.key=key;
 totals=batch_apply(a->e,a->count,batch_operation,&ctx);
 if(totals.failed>0)batch_results(a,totals);
 load(a);load(b);
 if(totals.failed>0)sprintf(status,"Batch: %d succeeded, %d failed",totals.ok,totals.failed);
 else sprintf(status,"%s %d entries",key=='c'?"Copied":key=='m'?"Moved":"Deleted",totals.ok);
}
static void action(int key) {
 Panel *a=&p[active],*b=&p[1-active]; char from[PATHLEN],to[PATHLEN],dest[PATHLEN],prompt[80]; Entry *e; int result;
 if(!a->count)return; if(batch_count(a->e,a->count)){batch_action(key,a,b);return;} e=&a->e[a->pos];
 if(e->dir && !strcmp(e->name,"..")){strcpy(status,"Cannot operate on parent directory");return;}
 if(!pathjoin(from,a->path,e->name)){strcpy(status,"Path too long");return;}
 if(key=='d') {
  sprintf(prompt,e->dir?"Delete %s and contents? Y/N":"Delete %s? Y/N",e->name);
  if(ask(prompt)){
   if(e->dir){if(delete_directory_tree(from,0))strcpy(status,"Delete failed; contents may be partially deleted");else strcpy(status,"Deleted");}
   else {errno=0;if(remove(from))sprintf(status,"Delete: %s",copy_error_text(errno));else strcpy(status,"Deleted");}
  }
 } else {
  if(!destination(dest,b->path))return;
  if(e->dir && !tree_absolute_path(dest)){strcpy(status,"Directory destination must be an absolute 8.3 path");return;}
  if(!pathjoin(to,dest,e->name)){strcpy(status,"Path too long");return;}
  if(!stricmp(from,to) || (e->dir && tree_same_or_child(from,to))){strcpy(status,"Cannot use source or its descendant as destination");return;}
  sprintf(prompt,"%s %s? Y/N",key=='c'?"Copy":"Move",e->name);
  if(confirm_dest_popup(prompt,dest)) {
   if(e->dir){last_copy_error.stage=0;result=transfer_directory_tree(from,to,key=='m');if(result==1)copy_failure_message(1);else if(result==2)strcpy(status,"Copied; source deletion incomplete");else strcpy(status,key=='m'?"Moved":"Copied");}
   else if(!copyfile(from,to))copy_failure_message(0);else if(key=='m' && remove(from))sprintf(status,"Copied; source delete: %s",copy_error_text(errno));else strcpy(status,key=='m'?"Moved":"Copied");
  }
 }
 load(a);load(b);
}
#include "path_input.inc"
#include "drive_list.inc"
/* Change a panel path without leaving DOS's per-drive working directory changed. */
static volatile unsigned last_harderr_code;
static volatile int harderr_seen;
static int _far mc98_harderr(unsigned deverr,unsigned errcode,unsigned _far *devhdr) {
 (void)deverr;(void)devhdr;
 last_harderr_code=errcode & 0xFFu;
 harderr_seen=1;
 _hardresume(_HARDERR_FAIL);
 return _HARDERR_FAIL;
}
static int panel_path(Panel *a,const char *path) {
 char saved[PATHLEN],resolved[PATHLEN]; int drive;
 drive=(path[0]|32)-'a'+1;
 if(drive<1 || drive>26 || path[1]!=':' || path[2]!='\\') {strcpy(status,"Use a full DOS path");return 0;}
 harderr_seen=0;
 if(!_getdcwd(drive,saved,PATHLEN)){
  if(harderr_seen)sprintf(status,"Drive %c: %s",path[0],harderr_text(last_harderr_code));
  else strcpy(status,"Cannot access drive");
  return 0;
 }
 harderr_seen=0;
 if(chdir(path)){
  if(harderr_seen)sprintf(status,"Drive %c: %s",path[0],harderr_text(last_harderr_code));
  else strcpy(status,"Cannot open path");
  return 0;
 }
 harderr_seen=0;
 if(!_getdcwd(drive,resolved,PATHLEN)){
  chdir(saved);
  if(harderr_seen)sprintf(status,"Drive %c: %s",path[0],harderr_text(last_harderr_code));
  else strcpy(status,"Cannot read path");
  return 0;
 }
 if(chdir(saved)){strcpy(status,"Cannot restore working directory");return 0;}
 strcpy(a->path,resolved); load(a); strcpy(status,"Path changed"); return 1;
}
static void gotopath(Panel *a) {
 char s[PATHLEN]; int n=0,c;
 strcpy(status,"Full DOS path, or drive letter then ENTER (ESC cancels):"); draw();
 put(0,23,"",80,0); s[0]=0; cursor_move(0,23); cursor_show();
 for(;;){c=keyread(); if(c==27){cursor_hide();return;} if(c==13)break;
  if(c==8){if(n)n--;}else if(c>=32 && c<127 && n<PATHLEN-1)s[n++]=(char)c;
  s[n]=0;put(0,23,s,80,0);cursor_move(n,23);
 }
 cursor_hide();
 if(!normalize_path_input(s,sizeof(s))){strcpy(status,"Use a drive letter or full DOS path");return;}
 panel_path(a,s);
}
static int drive_probe(int drive) {
 union REGS in,out;memset(&in,0,sizeof(in));in.x.ax=0x4408;in.h.bl=(unsigned char)drive;int86(0x21,&in,&out);
 return drive_probe_result(out.x.cflag!=0,out.x.ax);
}
static void drive_menu(Panel *a) {
 char names[26],state[26],label[40],target[4]="A:\\";int i,count=0,selected=0,top=0,c;
 for(i=1;i<=26;i++){int result=drive_probe(i);if(result){names[count]=(char)('A'+i-1);state[count]=(char)result;if((a->path[0]|32)==('a'+i-1))selected=count;count++;}}
 if(!count){strcpy(status,"No DOS drive candidates");return;}
 for(;;){
  if(selected<top)top=selected;if(selected>=top+16)top=selected-15;
  draw();put(22,2," Select DOS drive ",36,1);
  for(i=0;i<16;i++){
   if(top+i<count)sprintf(label," %c:  %s",names[top+i],state[top+i]==1?"detected":"unknown (?)");else label[0]=0;
   put(22,3+i,label,36,top+i==selected);
  }
  line(23,"UP/DOWN: select  ENTER: open root  ESC: cancel  ?: uncertain");
  c=keyread();if(c==27)return;if(c==13){target[0]=names[selected];panel_path(a,target);return;}
  if(c=='j'||c=='J')selected=drive_step(selected,count,1);else if(c=='k'||c=='K')selected=drive_step(selected,count,-1);
 }
}
#include "rename.inc"
static int rename_exists(const char *path) { struct find_t f; unsigned rc=_dos_findfirst(path,_A_NORMAL|_A_RDONLY|_A_HIDDEN|_A_SYSTEM|_A_SUBDIR|_A_ARCH,&f); return rename_find_result(rc); }
static void rename_entry(Panel *a) {
 char name[13],from[PATHLEN],to[PATHLEN],prompt[80]; int n=0,c,result; Entry *e;
 if(!a->count){strcpy(status,"Select a file or directory");return;}
 e=&a->e[a->pos]; if(!strcmp(e->name,"..")){strcpy(status,"Cannot rename parent directory");return;}
 strcpy(status,"New 8.3 name (ESC cancels):"); draw(); name[0]=0; put(0,23,name,80,0); cursor_move(0,23); cursor_show();
 for(;;){ c=keyread(); if(c==27){cursor_hide();return;} if(c==13)break; if(c==8){if(n)n--;} else if(c>=33 && c<127 && n<12)name[n++]=(char)c; name[n]=0; put(0,23,name,80,0); cursor_move(n,23); }
 cursor_hide();
 if(!rename_valid(name)){strcpy(status,"Invalid DOS 8.3 name");return;}
 if(rename_same(e->name,name)){strcpy(status,"Source and destination are the same");return;}
 if(!pathjoin(from,a->path,e->name)||!pathjoin(to,a->path,name)){strcpy(status,"Path too long");return;}
 sprintf(prompt,"Rename %s to %s? Y/N",e->name,name); if(!ask(prompt))return;
 errno=0;result=rename_checked(e->name,name,from,to,rename_exists,rename);
 if(result==0)strcpy(status,"Renamed"); else if(result==3)strcpy(status,"Destination already exists"); else if(result==4)strcpy(status,"Cannot check destination"); else sprintf(status,"Rename: %s",copy_error_text(errno));
 load(&p[0]); load(&p[1]);
}
static void makedir(Panel *a) { char name[13],path[PATHLEN]; int n=0,c; strcpy(status,"New directory name (ESC cancels):"); draw(); put(0,23,"",80,0); name[0]=0; cursor_move(0,23); cursor_show(); for(;;){c=keyread(); if(c==27){cursor_hide();return;} if(c==13)break; if(c==8){if(n)n--;} else if(c>=33 && c<127 && n<12 && !strchr("\\/:*?\"<>|",c))name[n++]=(char)c; name[n]=0; put(0,23,name,80,0); cursor_move(n,23); } cursor_hide(); if(!n || !strcmp(name,".") || !strcmp(name,"..") || !pathjoin(path,a->path,name)){strcpy(status,"Invalid name");return;} if(mkdir(path))strcpy(status,"Cannot create directory"); else {load(a);strcpy(status,"Directory created");} }
static int sjis_lead(unsigned char c) { return (c>=0x81 && c<=0x9f)||(c>=0xe0 && c<=0xef); }
#include "viewer.inc"
static int ask_name(char *name) { int n=0,c; name[0]=0; strcpy(status,"Archive name (.LZH or .RAR) in other panel, ESC cancels:"); draw(); put(0,23,"",80,0); cursor_move(0,23); cursor_show(); for(;;){c=keyread(); if(c==27){cursor_hide();return 0;} if(c==13)break; if(c==8){if(n)n--;} else if(c>=33 && c<127 && n<12 && !strchr("\\/:*?\"<>|",c))name[n++]=(char)c; name[n]=0; put(0,23,name,80,0); cursor_move(n,23); } cursor_hide(); return n>0 && strcmp(name,".") && strcmp(name,".."); }
static void run_external(int op) { Panel *a=&p[active],*b=&p[1-active]; char source[PATHLEN],target[PATHLEN],name[13],oldcwd[PATHLEN],*tool; struct find_t found; int kind,rc,old_drive,drive; unsigned drives; if(!a->count || a->e[a->pos].dir || !pathjoin(source,a->path,a->e[a->pos].name)){strcpy(status,"Select a file");return;} if(op==3){if(!*editor_tool){strcpy(status,editor_state==2?"Configured editor not found":"Editor not found; set MC98_EDITOR");return;} tool=editor_tool;} else if(op==2){if(!ask_name(name))return; kind=archive_kind(name); tool=kind==1?lha_tool:kind==2?rar_tool:0; if(!tool || !*tool){strcpy(status,"Unsupported format or tool not found");return;} if(!pathjoin(target,b->path,name)){strcpy(status,"Path too long");return;} if(!_dos_findfirst(target,_A_NORMAL|_A_RDONLY|_A_HIDDEN|_A_SYSTEM|_A_SUBDIR|_A_ARCH,&found)){strcpy(status,"Archive already exists");return;} if(!ask("Create new archive in other panel? Y/N"))return;} else {kind=archive_kind(a->e[a->pos].name);tool=kind==1?lha_tool:kind==2?rar_tool:0; if(!tool || !*tool){strcpy(status,"Archive tool not found on PATH");return;} if(op==1 && !ask("Extract to other panel? Y/N"))return; }
 old_drive=_getdrive(); drive=(b->path[0]|32)-'a'+1; oldcwd[0]=0; if(op==1 || op==2){if(!_getdcwd(drive,oldcwd,PATHLEN)){strcpy(status,"Cannot access destination drive");return;} _dos_setdrive(drive,&drives); if(chdir(b->path)){_dos_setdrive(old_drive,&drives);strcpy(status,"Cannot access destination");return;}} for(kind=0;kind<25;kind++)line(kind,""); cursor_move(0,0); cursor_show(); if(op==3)rc=spawnl(P_WAIT,tool,tool,source,NULL); else if(op==2)rc=spawnl(P_WAIT,tool,tool,"a",target,source,NULL); else rc=spawnl(P_WAIT,tool,tool,op==1?"x":"l",source,NULL); cursor_hide(); if(op==1 || op==2){chdir(oldcwd);_dos_setdrive(old_drive,&drives);} if(op!=3){printf("\r\nReturn code: %d. Press any key.\r\n",rc); keyread();} if(rc==-1)strcpy(status,"Could not start external program"); else sprintf(status,"External program returned %d",rc); load(a);load(b); }
static void position(Panel *a,int n) { if(!a->count){a->pos=a->top=0;return;} if(n<0)n=0; if(n>=a->count)n=a->count-1; a->pos=n; if(a->pos<a->top)a->top=a->pos; if(a->pos>=a->top+ROWS)a->top=a->pos-ROWS+1; }
static void shifted_action(int k) { Panel *a=&p[active]; switch(k) { case 0: position(a,0); break; case 1: position(a,a->count-1); break; case 2: position(a,a->pos-ROWS); break; case 3: position(a,a->pos+ROWS); break; case 4: viewer(a);break; case 5: run_external(1);break; case 6: run_external(2);break; case 7: run_external(3);break; case 8: run_external(0);break; } }
static void change_sort(Panel *a) {
 static const char *names[6]={"Name ascending","Name descending","Size ascending","Size descending","Date ascending","Date descending"};
 int i,k,c,selected=a->sort_mode,px=26,pw=28,py=6;
 char label[28];
 if(selected<0 || selected>=6)selected=0;
 for(;;){
  draw();
  for(k=0;k<pw;k++){
   SCREEN[py*80+px+k]=(k==0)?0x9C:((k==pw-1)?0x9D:0x95); ATTR[py*80+px+k]=0xA1;
   SCREEN[(py+7)*80+px+k]=(k==0)?0x9E:((k==pw-1)?0x9F:0x95); ATTR[(py+7)*80+px+k]=0xA1;
  }
  put(px+8,py," Sort order ",12,0); color(px+8,py,12,0xC5);
  for(i=0;i<6;i++){
   int row=py+1+i;
   SCREEN[row*80+px]=0x96; ATTR[row*80+px]=0xA1;
   SCREEN[row*80+px+pw-1]=0x96; ATTR[row*80+px+pw-1]=0xA1;
   sprintf(label,"%c %-23s",(i==a->sort_mode)?'*':' ',names[i]);
   put(px+1,row,label,pw-2,0);
   color(px+1,row,pw-2,i==selected?0xC5:0xE1);
  }
  line(23,"UP/DOWN: select  ENTER: apply sort  ESC: cancel");
  color(0,23,80,0xE1);
  c=keyread();
  if(c==27)return;
  if(c==13){
   a->sort_mode=selected;
   sort_entries(a->e,a->count,a->sort_mode);
   a->pos=a->top=0;
   strcpy(status,names[a->sort_mode]);
   return;
  }
  if(c=='j'||c=='J')selected=sort_menu_step(selected,1);
  else if(c=='k'||c=='K')selected=sort_menu_step(selected,-1);
 }
}
static int main_menu(void) {
 static const char *titles[]={"Left","File","Command","Options","Right"};
 static const int x[]={1,9,17,28,39};
 static const char *items[MENU_GROUPS][7]={
  {"Change path","Refresh",0,0,0,0,0},
  {"View","Edit","Copy","Move","Make directory","Delete","Rename"},
  {"Change path","Parent directory","Refresh",0,0,0,0},
  {"Single / two panels","Change color","Sort order",0,0,0,0},
  {"Change path","Refresh",0,0,0,0,0}
 };
 MenuState state;int i,k,rc,key,mx,mw=24,count,bot;char label[24];state.group=state.item=0;
 for(;;){
  draw();
  mx=x[state.group]-1; if(mx+mw>80)mx=80-mw;
  count=menu_counts[state.group]; bot=2+count;
  /* Highlight active menu title on row 0 in yellow reverse so selection stands out from cyan bar. */
  put(x[state.group],0,titles[state.group],(int)strlen(titles[state.group]),0);
  color(x[state.group],0,(int)strlen(titles[state.group]),0xC5);
  /* Draw bordered dropdown directly under row 0. */
  for(k=0;k<mw;k++){
   SCREEN[1*80+mx+k]=(k==0)?0x9C:((k==mw-1)?0x9D:0x95); ATTR[1*80+mx+k]=0xA1;
   SCREEN[bot*80+mx+k]=(k==0)?0x9E:((k==mw-1)?0x9F:0x95); ATTR[bot*80+mx+k]=0xA1;
  }
  for(i=0;i<count;i++){
   int row=2+i;
   SCREEN[row*80+mx]=0x96; ATTR[row*80+mx]=0xA1;
   SCREEN[row*80+mx+mw-1]=0x96; ATTR[row*80+mx+mw-1]=0xA1;
   sprintf(label," %-20s ",items[state.group][i]);
   put(mx+1,row,label,mw-2,0);
   color(mx+1,row,mw-2,i==state.item?0xC5:0xE1);
  }
  line(23,"LEFT/RIGHT: menu  UP/DOWN: item  ENTER: select  ESC: cancel");
  color(0,23,80,0xE1);
  key=keyread();rc=menu_step(&state,key);if(rc)return rc;
 }
}
static void menu_action(int choice,Panel *a) {
 switch(choice){
 case 1:viewer(a);break; case 2:run_external(3);break;
 case 3:action('c');break; case 4:action('m');break; case 5:makedir(a);break;
 case 6:action('d');break; case 7:rename_entry(a);break;
 case 8:gotopath(a);break; case 9:up(a);break;
 case 10:tools_refresh();load(&p[0]);load(&p[1]);strcpy(status,"Refreshed");break;
 case 11:single_panel=!single_panel;strcpy(status,single_panel?"Single panel mode":"Two panel mode");break;
 case 12:color_scheme=!color_scheme;strcpy(status,color_scheme?"Color: blue":"Color: cyan");break;
 case 13:change_sort(a);break;
 case 101:gotopath(&p[0]);break; case 102:load(&p[0]);strcpy(status,"Left panel refreshed");break;
 case 103:gotopath(&p[1]);break; case 104:load(&p[1]);strcpy(status,"Right panel refreshed");break;
 }
}
int main(int argc,char **argv) { int c,has_ini,ini_loaded=0; char original[PATHLEN],ini_path[PATHLEN]; _harderr(mc98_harderr); save_screen(SCREEN,ATTR,saved_screen,saved_attributes); cursor_hide(); config_defaults(&app_cfg); has_ini=config_ini_path(ini_path,sizeof(ini_path),argc>0?argv[0]:0); if(has_ini)ini_loaded=config_load_file(&app_cfg,ini_path); color_scheme=app_cfg.color_scheme; single_panel=app_cfg.single_panel; p[0].sort_mode=p[1].sort_mode=app_cfg.sort_mode; if(!getcwd(original,PATHLEN))original[0]=0; if(original[0])strcpy(p[0].path,original); else strcpy(p[0].path,"A:\\"); tools_refresh(); load(&p[0]); p[1]=p[0]; strcpy(status,"Ready"); for(;;){ Panel *a=&p[active]; draw(); c=keyread(); if(c>=0x300 && c<=0x309){ if(c==0x309){if(ask("Exit MC98? Y/N"))break;continue;} shifted_action(c-0x300); continue; } if(c==256+0x62){help_screen();continue;} else if(c==256+0x63)c='r'; else if(c==256+0x64){viewer(a);continue;} else if(c==256+0x65){run_external(3);continue;} else if(c==256+0x66)c='c'; else if(c==256+0x67)c='m'; else if(c==256+0x68)c='n'; else if(c==256+0x69)c='d'; else if(c==256+0x6a){int choice=main_menu();if(choice>0)menu_action(choice,a);continue;} else if(c==256+0x6b)c='q'; if(c>='A'&&c<='Z')c+=32; if(is_quit_key(c)){if(ask("Exit MC98? Y/N"))break;continue;} if(c==' '){if(!a->count || !batch_toggle(&a->e[a->pos]))strcpy(status,"Cannot mark parent or empty list");else {strcpy(status,"Mark toggled");if(a->pos+1<a->count){a->pos++;if(a->pos>=a->top+ROWS)a->top++;}}} else if(c=='s'){change_sort(a);} else if(c=='t'){color_scheme=!color_scheme; strcpy(status,color_scheme?"Color: blue":"Color: cyan");} else if(c==9)active=1-active; else if(c==0x236){position(a,a->pos+ROWS);} else if(c==0x237){position(a,a->pos-ROWS);} else if(c=='j' && a->pos+1<a->count){a->pos++;if(a->pos>=a->top+ROWS)a->top++;} else if(c=='k' && a->pos>0){a->pos--;if(a->pos<a->top)a->top--;} else if(c=='u'||c==8)up(a); else if(c=='g')gotopath(a); else if(c=='v')drive_menu(a); else if(c=='n')makedir(a); else if(c=='e')rename_entry(a); else if(c=='r'){tools_refresh();load(&p[0]);load(&p[1]);strcpy(status,"Refreshed");} else if(c==13 && a->count){if(a->e[a->pos].dir){if(!strcmp(a->e[a->pos].name,".."))up(a); else {char path[PATHLEN]; if(pathjoin(path,a->path,a->e[a->pos].name)){strcpy(a->path,path);load(a);}else strcpy(status,"Path too long");}} else viewer(a);} else if(c=='c'||c=='m'||c=='d')action(c); } if(config_should_write_on_exit(has_ini,ini_loaded))config_write_template(ini_path); if(original[0])chdir(original); restore_screen(SCREEN,ATTR,saved_screen,saved_attributes); cursor_show(); return 0; }
