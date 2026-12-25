#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "../src/file_copy.inc"
static int which,reads,removes,closes;
static int open_src(const char *s,void *c){(void)s;(void)c;if(which==1){errno=ENOENT;return -1;}return 10;}
static int create_dst(const char *s,void *c){(void)s;(void)c;if(which==2){errno=EEXIST;return -1;}return 20;}
static int read_data(int fd,char *p,int n,void *c){(void)fd;(void)n;(void)c;if(which==3){errno=EIO;return -1;}if(reads++)return 0;memcpy(p,"abc",3);return 3;}
static int write_data(int fd,const char *p,int n,void *c){(void)fd;(void)p;(void)c;if(which==4){errno=EACCES;return -1;}if(which==5 || which==8)return n-1;return n;}
static int close_file(int fd,void *c){(void)c;closes++;if(which==6 && fd==20){errno=EIO;return -1;}if(which==7 && fd==10){errno=EIO;return -1;}return 0;}
static int remove_dest(const char *s,void *c){(void)s;(void)c;removes++;return which==8;}
int main(void){
 CopyOps ops={open_src,create_dst,read_data,write_data,close_file,remove_dest,0};CopyResult r;char buf[16];
 which=0;reads=removes=closes=0;r=copy_stream("a","b",buf,sizeof(buf),&ops);assert(!r.stage && !removes && closes==2);
 which=1;reads=removes=closes=0;r=copy_stream("a","b",buf,sizeof(buf),&ops);assert(r.stage==1 && r.error==ENOENT && !removes && !closes);
 which=2;reads=removes=closes=0;r=copy_stream("a","b",buf,sizeof(buf),&ops);assert(r.stage==2 && r.error==EEXIST && !removes && closes==1);
 which=3;reads=removes=closes=0;r=copy_stream("a","b",buf,sizeof(buf),&ops);assert(r.stage==3 && r.cleanup==1 && removes==1 && closes==2);
 which=4;reads=removes=closes=0;r=copy_stream("a","b",buf,sizeof(buf),&ops);assert(r.stage==4 && r.error==EACCES && r.cleanup==1);
 which=5;reads=removes=closes=0;r=copy_stream("a","b",buf,sizeof(buf),&ops);assert(r.stage==4 && r.error==ENOSPC && r.cleanup==1);
 which=6;reads=removes=closes=0;r=copy_stream("a","b",buf,sizeof(buf),&ops);assert(r.stage==5 && r.cleanup==1 && closes==2);
 which=7;reads=removes=closes=0;r=copy_stream("a","b",buf,sizeof(buf),&ops);assert(r.stage==5 && r.cleanup==1 && closes==2);
 which=8;reads=removes=closes=0; /* Force cleanup failure after a short write. */
 r=copy_stream("a","b",buf,sizeof(buf),&ops);assert(r.stage==4 && r.error==ENOSPC && r.cleanup==2 && removes==1);
 assert(!strcmp(copy_error_text(EEXIST),"destination exists") && !strcmp(copy_error_text(ENOSPC),"disk full"));
 assert(!strcmp(copy_error_text(EACCES),"access denied/read-only") && !strcmp(copy_error_text(ENOENT),"path not found"));
 puts("file copy error tests passed");return 0;
}
