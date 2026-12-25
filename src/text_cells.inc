/* Convert a valid Shift-JIS pair to PC-98 left/right text VRAM cells. */
static int sjis_cells(unsigned char lead,unsigned char trail,unsigned short *left,unsigned short *right) {
 int row,cell;
 if(!((lead>=0x81 && lead<=0x9f)||(lead>=0xe0 && lead<=0xef)))return 0;
 if(trail<0x40 || trail==0x7f || trail>0xfc)return 0;
 row=((lead<0xa0?lead-0x81:lead-0xc1)*2)+0x21;
 if(trail>=0x9f){row++;cell=trail-0x7e;}else cell=trail-(trail<0x7f?0x1f:0x20);
 *left=(unsigned short)((cell<<8)|(row-0x20));
 *right=(unsigned short)(((cell|0x80)<<8)|(row-0x20));
 return 1;
}
static int sjis_is_lead(unsigned char c) { return (c>=0x81 && c<=0x9f)||(c>=0xe0 && c<=0xef); }
/* Return consumed bytes; 0 pads after NUL, 2 occupies two cells. */
static int text_cell_next(const unsigned char *text,int columns,unsigned short *left,unsigned short *right) {
 unsigned char c=*text;
 if(!c){*left=' ';return 0;}
 if(sjis_is_lead(c)){
  if(columns>=2 && text[1] && sjis_cells(c,text[1],left,right))return 2;
  *left='?';return 1;
 }
 *left=c;return 1;
}
/* A Shift-JIS trail byte 0x5c is part of the name, not a path separator. */
static const char *dos_last_separator(const char *path) {
 const unsigned char *p=(const unsigned char *)path,*last=0; unsigned short left,right;
 while(*p){
  if(sjis_is_lead(*p) && p[1] && sjis_cells(*p,p[1],&left,&right)){p+=2;continue;}
  if(*p=='\\')last=p;
  p++;
 }
 return (const char *)last;
}
static int dos_ends_with_separator(const char *path) {
 const char *last=dos_last_separator(path);
 return last && last[1]==0;
}
