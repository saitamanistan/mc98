/* Viewer rows are measured in display cells, including wrapped lines. */
static int viewer_hit_attr(long pos,long hl_start,int hl_len) {
 return (hl_len>0 && pos>=hl_start && pos<hl_start+hl_len) ? 0xC5 : 0xE1;
}
static long viewer_row_hl(int fd,long start,int screen_row,long hl_start,int hl_len) {
 char ch; unsigned char lead,trail,attr; int n=0,jisrow,jiscell,k; long pos=start;
 if(lseek(fd,start,SEEK_SET)<0)return start;
 while(n<78 && read(fd,&ch,1)==1) {
  lead=(unsigned char)ch;
  if(lead=='\r'){pos++;continue;}
  if(lead=='\n')break;
  if(sjis_lead(lead)) {
   if(n>=77){lseek(fd,-1L,SEEK_CUR);break;}
   if(read(fd,&ch,1)!=1)break;
   trail=(unsigned char)ch;
   if(trail<0x40 || trail==0x7f || trail>0xfc){lseek(fd,-1L,SEEK_CUR);lead='?';}
   else {
    if(screen_row>=0){
     jisrow=((lead<0xa0?lead-0x81:lead-0xc1)*2)+0x21;
     if(trail>=0x9f){jisrow++;jiscell=trail-0x7e;}
     else jiscell=trail-(trail<0x7f?0x1f:0x20);
     attr=(unsigned char)((viewer_hit_attr(pos,hl_start,hl_len)==0xC5 || viewer_hit_attr(pos+1,hl_start,hl_len)==0xC5)?0xC5:0xE1);
     k=screen_row*80+n;
     SCREEN[k]=(unsigned short)(((unsigned)jiscell<<8)|(jisrow-0x20));
     SCREEN[k+1]=(unsigned short)((((unsigned)jiscell|0x80)<<8)|(jisrow-0x20));
     ATTR[k]=ATTR[k+1]=attr;
    }
    pos+=2; n+=2; continue;
   }
  }
  if(lead<32)lead='.';
  if(screen_row>=0){k=screen_row*80+n;SCREEN[k]=lead;ATTR[k]=viewer_hit_attr(pos,hl_start,hl_len);}
  pos++; n++;
 }
 if(screen_row>=0){
  while(n<80){k=screen_row*80+n;SCREEN[k]=' ';ATTR[k]=0xE1;n++;}
 }
 return lseek(fd,0,SEEK_CUR);
}
static long viewer_row(int fd,long start,int screen_row) {
 return viewer_row_hl(fd,start,screen_row,-1L,0);
}
static void viewer_clear_row(int screen_row) {
 int n,base=screen_row*80;
 for(n=0;n<80;n++){SCREEN[base+n]=' ';ATTR[base+n]=0xE1;}
}
/* Shift body rows (1..21) in place so 1-line scrolling avoids full-screen blanking. */
static void viewer_shift_rows(int delta) {
 int r,c,src,dst;
 if(delta>0){
  for(r=1;r<21;r++){
   dst=r*80;src=(r+1)*80;
   for(c=0;c<80;c++){SCREEN[dst+c]=SCREEN[src+c];ATTR[dst+c]=ATTR[src+c];}
  }
 } else if(delta<0){
  for(r=21;r>1;r--){
   dst=r*80;src=(r-1)*80;
   for(c=0;c<80;c++){SCREEN[dst+c]=SCREEN[src+c];ATTR[dst+c]=ATTR[src+c];}
  }
 }
}
#define VIEWER_HIST_CAP 256
#define VIEWER_PGDN 0x236
#define VIEWER_PGUP 0x237
typedef struct {
 long offsets[VIEWER_HIST_CAP];
 int head;
 int count;
} ViewerHist;
static void vhist_reset(ViewerHist *h) { h->head=0; h->count=0; }
static void vhist_push(ViewerHist *h,long offset) {
 h->offsets[h->head]=offset;
 h->head=(h->head+1)%VIEWER_HIST_CAP;
 if(h->count<VIEWER_HIST_CAP)h->count++;
}
static int vhist_pop(ViewerHist *h,int steps,long *out) {
 int i;
 if(steps<=0 || h->count<steps)return 0;
 for(i=0;i<steps;i++){
  h->head=(h->head+VIEWER_HIST_CAP-1)%VIEWER_HIST_CAP;
  h->count--;
  *out=h->offsets[h->head];
 }
 return 1;
}
/* Buffered forward scan used only on cache miss (e.g. after search or beyond history). */
static long viewer_previous(int fd,long pos,int count) {
 unsigned char buf[512];
 long current=0,history[21],bstart=0;
 int n=0,i,blen=0,bpos=0,col=0;
 unsigned char lead,trail;
 long row_start=0;
 if(pos<=0)return 0;
 if(lseek(fd,0,SEEK_SET)<0)return 0;
 while(current<pos){
  if(bpos>=blen){
   bstart=current;
   blen=read(fd,buf,sizeof(buf));
   bpos=0;
   if(blen<=0)break;
  }
  lead=buf[bpos++];
  current++;
  if(lead=='\r')continue;
  if(lead=='\n'){
   if(n<21)history[n++]=row_start;
   else {for(i=1;i<21;i++)history[i-1]=history[i];history[20]=row_start;}
   row_start=current;col=0;
   continue;
  }
  if(sjis_lead(lead)){
   if(col>=77){
    if(n<21)history[n++]=row_start;
    else {for(i=1;i<21;i++)history[i-1]=history[i];history[20]=row_start;}
    row_start=current-1;col=0;
    bpos--;current--;
    continue;
   }
   if(bpos>=blen){
    bstart=current;
    blen=read(fd,buf,sizeof(buf));
    bpos=0;
    if(blen<=0)break;
   }
   trail=buf[bpos++];
   if(trail<0x40 || trail==0x7f || trail>0xfc){
    bpos--;
    col++;
   } else {
    current++;
    col+=2;
   }
  } else {
   col++;
  }
  if(col>=78){
   if(n<21)history[n++]=row_start;
   else {for(i=1;i<21;i++)history[i-1]=history[i];history[20]=row_start;}
   row_start=current;col=0;
  }
 }
 (void)bstart;
 if(!n)return 0;
 return history[n>count?n-count:0];
}
static int viewer_search(int fd,const char *query,long start,long *found,long *row) {
 char ch; int i,qlen=strlen(query); long candidate=start,current,next;
 if(!qlen)return 0;
 for(;;candidate++) {
  if(lseek(fd,candidate,SEEK_SET)<0 || read(fd,&ch,1)!=1)return 0;
  for(i=0;i<qlen;i++){
   unsigned char a=(unsigned char)ch,b=(unsigned char)query[i];
   if(a>='A' && a<='Z')a+=32;
   if(b>='A' && b<='Z')b+=32;
   if(a!=b)break;
   if(i+1<qlen && read(fd,&ch,1)!=1)break;
  }
  if(i==qlen){
   *found=candidate; current=0;
   while(current<candidate){next=viewer_row(fd,current,-1);if(next<=current || next>candidate)break;current=next;}
   *row=current; return 1;
  }
 }
}
static int viewer_search_prev(int fd,const char *query,long before,long *found,long *row) {
 char ch; int i,qlen=(int)strlen(query); long candidate,current,next;
 if(!qlen || before<=0)return 0;
 for(candidate=before-1;candidate>=0;candidate--){
  if(lseek(fd,candidate,SEEK_SET)<0 || read(fd,&ch,1)!=1)continue;
  for(i=0;i<qlen;i++){
   unsigned char a=(unsigned char)ch,b=(unsigned char)query[i];
   if(a>='A' && a<='Z')a+=32;
   if(b>='A' && b<='Z')b+=32;
   if(a!=b)break;
   if(i+1<qlen && read(fd,&ch,1)!=1)break;
  }
  if(i==qlen){
   *found=candidate; current=0;
   while(current<candidate){next=viewer_row(fd,current,-1);if(next<=current || next>candidate)break;current=next;}
   *row=current; return 1;
  }
 }
 return 0;
}
#ifndef VIEWER_CORE_ONLY
static void viewer_wait_vsync(void) {
 unsigned tries=0;
 while((inp(0x60)&0x20)!=0 && tries<30000u)tries++;
 tries=0;
 while((inp(0x60)&0x20)==0 && tries<30000u)tries++;
}
static void viewer(Panel *a) {
 char path[PATHLEN],query[64],prompt[80],message[80],status_buf[80],last_status[80];
 int fd,c,i,n,eof,redraw_mode;
 long top=0,next,rows[22],found=-1,search_start,new_top;
 ViewerHist hist;
 if(!a->count || a->e[a->pos].dir || !pathjoin(path,a->path,a->e[a->pos].name))return;
 fd=open(path,O_RDONLY|O_BINARY); if(fd<0){strcpy(status,"Cannot open file");return;}
 query[0]=message[0]=last_status[0]=0;
 for(i=0;i<22;i++)rows[i]=0;
 vhist_reset(&hist);
 eof=0; next=0;
 /* Draw static chrome once to avoid blanking the screen on every scroll step. */
 viewer_wait_vsync();
 put(0,0,path,80,1);
 line(22,"");
 line(23,"UP/DN: scroll  PGUP/PGDN: page  /: search  N/P: match  Q: close");
 functionbar(shift_state);
 redraw_mode=3; /* 3=full body, 1=scroll down 1, -1=scroll up 1, 0=chrome/status only */
 for(;;){
  if(redraw_mode==3){
   viewer_wait_vsync();
   rows[0]=top; eof=0;
   for(i=0;i<21;i++){
    int hl_len=found>=0?(int)strlen(query):0;
    rows[i+1]=viewer_row_hl(fd,rows[i],i+1,found,hl_len);
    if(rows[i+1]<=rows[i]){
     eof=1;
     for(;i<21;i++){viewer_clear_row(i+1);rows[i+1]=rows[i];}
     break;
    }
   }
   next=rows[21];
  } else if(redraw_mode==1){
   viewer_wait_vsync();
   viewer_shift_rows(1);
   for(i=0;i<21;i++)rows[i]=rows[i+1];
   rows[21]=viewer_row(fd,rows[20],21);
   if(rows[21]<=rows[20]){eof=1;viewer_clear_row(21);rows[21]=rows[20];}
   else eof=0;
   top=rows[0]; next=rows[21];
  } else if(redraw_mode==-1){
   viewer_wait_vsync();
   viewer_shift_rows(-1);
   for(i=21;i>0;i--)rows[i]=rows[i-1];
   rows[0]=top;
   viewer_row(fd,rows[0],1);
   eof=(rows[21]<=rows[20]);
   next=rows[21];
  }
  if(*message)strcpy(status_buf,message);
  else if(eof)strcpy(status_buf,"End of file");
  else status_buf[0]=0;
  if(strcmp(status_buf,last_status)){line(22,status_buf);strcpy(last_status,status_buf);}
  c=keyread(); message[0]=0; redraw_mode=0;
  if(c=='q'||c=='Q'||c==27)break;
  if(c=='j' || c=='J'){
   if(rows[1]>top){
    int had_hit=(found>=0);
    vhist_push(&hist,top);found=-1;
    if(had_hit){top=rows[1];redraw_mode=3;}else redraw_mode=1;
   }
  } else if(c=='k' || c=='K'){
   int had_hit=(found>=0);
   if(vhist_pop(&hist,1,&new_top)){top=new_top;found=-1;redraw_mode=had_hit?3:-1;}
   else {new_top=viewer_previous(fd,top,1);if(new_top<top){top=new_top;found=-1;redraw_mode=had_hit?3:-1;}}
  } else if(c==' ' || c==13 || c==VIEWER_PGDN){
   if(next>top){
    for(i=0;i<21 && rows[i]<next;i++)vhist_push(&hist,rows[i]);
    top=next;found=-1;redraw_mode=3;
   }
  } else if(c=='b'||c=='B'||c==VIEWER_PGUP){
   if(vhist_pop(&hist,21,&new_top)){top=new_top;found=-1;redraw_mode=3;}
   else {new_top=viewer_previous(fd,top,21);if(new_top<top){vhist_reset(&hist);top=new_top;found=-1;redraw_mode=3;}}
  } else if(c=='/' || c=='n' || c=='N'){
   if(c=='/'){
    int had_hit=(found>=0);
    n=0; query[0]=0; cursor_show();
    for(;;){
     sprintf(prompt,"Search (ASCII, case-insensitive): %s",query);line(22,prompt);strcpy(last_status,prompt);
     cursor_move(34+n,22);
     c=keyread(); if(c==27){query[0]=0;break;} if(c==13)break;
     if(c==8){if(n)query[--n]=0;}
     else if(c>=32 && c<127 && n<40){query[n++]=(char)c;query[n]=0;}
    }
    cursor_hide();
    found=-1;
    if(had_hit && !*query)redraw_mode=3;
   }
   if(*query){
    int had_hit=(found>=0);
    search_start=found>=0?found+1:top;
    if(viewer_search(fd,query,search_start,&found,&top)){vhist_reset(&hist);strcpy(message,"Match found; N: next, P: prev");redraw_mode=3;}
    else {found=-1;strcpy(message,"No further match");if(had_hit)redraw_mode=3;}
   }
  } else if(c=='p' || c=='P'){
   if(*query){
    int had_hit=(found>=0);
    search_start=found>=0?found:top;
    if(viewer_search_prev(fd,query,search_start,&found,&top)){vhist_reset(&hist);strcpy(message,"Match found; N: next, P: prev");redraw_mode=3;}
    else {found=-1;strcpy(message,"No previous match");if(had_hit)redraw_mode=3;}
   }
  }
 }
 close(fd); strcpy(status,"Viewer closed");
}

#endif /* VIEWER_CORE_ONLY */
