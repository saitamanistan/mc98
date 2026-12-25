/* Viewer rows are measured in display cells, including wrapped lines. */
static long viewer_row(int fd,long start,int screen_row) {
 char ch; unsigned char lead,trail; int n=0,jisrow,jiscell,k;
 if(lseek(fd,start,SEEK_SET)<0)return start;
 while(n<78 && read(fd,&ch,1)==1) {
  lead=(unsigned char)ch;
  if(lead=='\r')continue;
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
     k=screen_row*80+n;
     SCREEN[k]=(unsigned short)(((unsigned)jiscell<<8)|(jisrow-0x20));
     SCREEN[k+1]=(unsigned short)((((unsigned)jiscell|0x80)<<8)|(jisrow-0x20));
     ATTR[k]=ATTR[k+1]=0xE1;
    }
    n+=2; continue;
   }
  }
  if(lead<32)lead='.';
  if(screen_row>=0){k=screen_row*80+n;SCREEN[k]=lead;ATTR[k]=0xE1;}
  n++;
 }
 return lseek(fd,0,SEEK_CUR);
}
static long viewer_previous(int fd,long pos,int count) {
 long current=0,next,history[21]; int n=0,i;
 while(current<pos) {
  next=viewer_row(fd,current,-1);
  if(next<=current || next>pos)break;
  if(n<21)history[n++]=current;
  else {for(i=1;i<21;i++)history[i-1]=history[i];history[20]=current;}
  current=next;
 }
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
#ifndef VIEWER_CORE_ONLY
static void viewer(Panel *a) {
 char path[PATHLEN],query[64],prompt[80],message[80];
 int fd,c,i,n,eof; long top=0,next,rows[22],found=-1,search_start;
 if(!a->count || a->e[a->pos].dir || !pathjoin(path,a->path,a->e[a->pos].name))return;
 fd=open(path,O_RDONLY|O_BINARY); if(fd<0){strcpy(status,"Cannot open file");return;}
 query[0]=message[0]=0;
 for(;;){
  for(i=0;i<25;i++)line(i,"");
  put(0,0,path,80,1); rows[0]=top; eof=0;
  for(i=0;i<21;i++){
   rows[i+1]=viewer_row(fd,rows[i],i+1);
   if(rows[i+1]<=rows[i]){eof=1;break;}
  }
  next=eof?rows[i]:rows[21];
  line(22,*message?message:(eof?"End of file":""));
  line(23,"UP/DOWN: scroll  SPACE/B: page  /: search  N: next  Q: close");
  functionbar(shift_state); c=keyread(); message[0]=0;
  if(c=='q'||c=='Q'||c==27)break;
  if(c=='j' || c=='J'){if(rows[1]>top){top=rows[1];found=-1;}}
  else if(c=='k' || c=='K'){top=viewer_previous(fd,top,1);found=-1;}
  else if(c==' ' || c==13){if(next>top){top=next;found=-1;}}
  else if(c=='b'||c=='B'){top=viewer_previous(fd,top,21);found=-1;}
  else if(c=='/' || c=='n' || c=='N'){
   if(c=='/'){
    n=0; query[0]=0;
    for(;;){
     sprintf(prompt,"Search (ASCII, case-insensitive): %s",query);line(22,prompt);
     c=keyread(); if(c==27){query[0]=0;break;} if(c==13)break;
     if(c==8){if(n)query[--n]=0;}
     else if(c>=32 && c<127 && n<40){query[n++]=(char)c;query[n]=0;}
    }
    found=-1;
   }
   if(*query){
    search_start=found>=0?found+1:top;
    if(viewer_search(fd,query,search_start,&found,&top))strcpy(message,"Match found; N: next match");
    else {found=-1;strcpy(message,"No further match");}
   }
  }
 }
 close(fd); strcpy(status,"Viewer closed");
}

#endif /* VIEWER_CORE_ONLY */
