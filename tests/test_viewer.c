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
 puts("viewer core tests passed");return 0;
}
