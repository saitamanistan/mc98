#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
static unsigned short screen_cells[2000],attribute_cells[2000];
#define SCREEN screen_cells
#define ATTR attribute_cells
static int sjis_lead(unsigned char c) { return (c>=0x81 && c<=0x9f)||(c>=0xe0 && c<=0xef); }
#define VIEWER_CORE_ONLY
#include "../src/viewer.inc"
int main(void) {
 FILE *f=tmpfile();int fd,i;long found,row,next;char data[82];
 assert(f);fd=fileno(f);
 assert(viewer_row(fd,0,-1)==0 && !viewer_search(fd,"x",0,&found,&row));
 assert(fwrite("Alpha\r\nBeTa\r\nalpha\r\n",1,19,f)==19);fflush(f);
 assert(viewer_row(fd,0,-1)==7);
 assert(viewer_search(fd,"ALPHA",0,&found,&row) && found==0 && row==0);
 assert(viewer_search(fd,"aLpHa",1,&found,&row) && found==13 && row==13);
 assert(!viewer_search(fd,"missing",0,&found,&row) && !viewer_search(fd,"",0,&found,&row));
 assert(viewer_previous(fd,13,1)==7 && viewer_previous(fd,13,2)==0);
 fclose(f);
 f=tmpfile();assert(f);fd=fileno(f);for(i=0;i<80;i++)data[i]='X';data[80]='\n';
 assert(fwrite(data,1,81,f)==81);fflush(f);next=viewer_row(fd,0,1);assert(next==78 && SCREEN[80]=='X' && SCREEN[157]=='X');assert(viewer_row(fd,next,-1)==81);fclose(f);
 f=tmpfile();assert(f);fd=fileno(f);data[0]=(char)0x82;data[1]=(char)0xa0;data[2]='\n';assert(fwrite(data,1,3,f)==3);fflush(f);assert(viewer_row(fd,0,1)==3 && SCREEN[80]==0x2204 && SCREEN[81]==0xa204);fclose(f);
 /* Trailing cell clearing overwrites old characters without full-screen blanking. */
 for(i=0;i<80;i++){SCREEN[80+i]='Z';ATTR[80+i]=0xC5;}
 f=tmpfile();assert(f);fd=fileno(f);assert(fwrite("Hi\n",1,3,f)==3);fflush(f);
 assert(viewer_row(fd,0,1)==3 && SCREEN[80]=='H' && SCREEN[81]=='i' && SCREEN[82]==' ' && SCREEN[159]==' ' && ATTR[82]==0xE1 && ATTR[159]==0xE1);fclose(f);
 /* Differential row shifting preserves header (row 0) and status (row 22). */
 for(i=0;i<25;i++){SCREEN[i*80]=(unsigned short)('A'+i);ATTR[i*80]=(unsigned char)(0x10+i);}
 viewer_shift_rows(1);
 assert(SCREEN[0]=='A' && SCREEN[80]=='C' && SCREEN[20*80]=='V' && SCREEN[22*80]=='W');
 for(i=0;i<25;i++){SCREEN[i*80]=(unsigned short)('A'+i);ATTR[i*80]=(unsigned char)(0x10+i);}
 viewer_shift_rows(-1);
 assert(SCREEN[0]=='A' && SCREEN[2*80]=='B' && SCREEN[21*80]=='U' && SCREEN[22*80]=='W');
 viewer_clear_row(21);
 assert(SCREEN[21*80]==' ' && SCREEN[21*80+79]==' ' && ATTR[21*80]==0xE1);
 /* Viewer history cache: O(1) back-scroll, ring wrap, and miss detection. */
 {
  ViewerHist h; long out=-1;
  vhist_reset(&h);
  assert(!vhist_pop(&h,1,&out));
  vhist_push(&h,10);vhist_push(&h,20);vhist_push(&h,30);
  assert(vhist_pop(&h,1,&out) && out==30);
  assert(vhist_pop(&h,2,&out) && out==10);
  assert(!vhist_pop(&h,1,&out));
  for(i=0;i<VIEWER_HIST_CAP+10;i++)vhist_push(&h,(long)(i*100));
  assert(h.count==VIEWER_HIST_CAP);
  assert(vhist_pop(&h,1,&out) && out==(long)((VIEWER_HIST_CAP+9)*100));
  assert(!vhist_pop(&h,VIEWER_HIST_CAP,&out));
 }
 /* Buffered viewer_previous across 512-byte boundary. */
 f=tmpfile();assert(f);fd=fileno(f);
 for(i=0;i<100;i++)assert(fprintf(f,"LINE%03d\r\n",i)==9);
 fflush(f);
 assert(viewer_previous(fd,900,1)==891 && viewer_previous(fd,900,21)==711);
 assert(viewer_previous(fd,9,1)==0 && viewer_previous(fd,0,1)==0);
 fclose(f);
 /* Search hit highlight marks exact matched bytes in yellow reverse (0xC5). */
 f=tmpfile();assert(f);fd=fileno(f);
 assert(fwrite("foo needle bar\n",1,15,f)==15);fflush(f);
 assert(viewer_row_hl(fd,0,1,4,6)==15);
 for(i=0;i<14;i++)assert(ATTR[80+i]==((i>=4 && i<10)?0xC5:0xE1));
 assert(ATTR[80+14]==0xE1);
 assert(viewer_row_hl(fd,0,1,-1,0)==15);
 for(i=0;i<14;i++)assert(ATTR[80+i]==0xE1);
 fclose(f);
 /* Backward search (P) finds previous match case-insensitively and stops at 0. */
 f=tmpfile();assert(f);fd=fileno(f);
 assert(fwrite("Alpha\r\nBeTa\r\nalpha\r\n",1,19,f)==19);fflush(f);
 assert(viewer_search_prev(fd,"ALPHA",19,&found,&row) && found==13 && row==13);
 assert(viewer_search_prev(fd,"aLpHa",13,&found,&row) && found==0 && row==0);
 assert(!viewer_search_prev(fd,"ALPHA",0,&found,&row));
 assert(!viewer_search_prev(fd,"missing",19,&found,&row));
 assert(!viewer_search_prev(fd,"",19,&found,&row));
 fclose(f);
 puts("viewer core tests passed");return 0;
}
