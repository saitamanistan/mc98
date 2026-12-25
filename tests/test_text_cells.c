#include <assert.h>
#include <stdio.h>
#include "../src/text_cells.inc"
int main(void) {
 unsigned short l=0,r=0;
 assert(sjis_cells(0x82,0xa0,&l,&r) && l==0x2204 && r==0xa204);
 assert(sjis_cells(0x81,0x40,&l,&r) && l==0x2101 && r==0xa101);
 assert(sjis_cells(0xef,0xfc,&l,&r));
 assert(!sjis_cells(0x80,0x40,&l,&r) && !sjis_cells(0xa0,0x40,&l,&r));
 assert(!sjis_cells(0xf0,0x40,&l,&r) && !sjis_cells(0x81,0x3f,&l,&r));
 assert(!sjis_cells(0x81,0x7f,&l,&r) && !sjis_cells(0x81,0xfd,&l,&r));
 assert(sjis_is_lead(0x81) && sjis_is_lead(0xef) && !sjis_is_lead(0xa1));
 { const unsigned char pair[]={0x82,0xa0,0},bad[]={0x82,0x7f,0},half[]={0xa6,0},empty[]={0};
  assert(text_cell_next(pair,2,&l,&r)==2 && l==0x2204 && r==0xa204);
  assert(text_cell_next(pair,1,&l,&r)==1 && l=='?');
  assert(text_cell_next(bad,2,&l,&r)==1 && l=='?');
  assert(text_cell_next(half,1,&l,&r)==1 && l==0xa6);
  assert(text_cell_next(empty,1,&l,&r)==0 && l==' ');
 }
 { char name[]={'A',':','\\',(char)0x81,(char)0x5c,0};
   char nested[]={'A',':','\\',(char)0x81,(char)0x5c,'\\','X',0};
   assert(dos_last_separator(name)==name+2 && !dos_ends_with_separator(name));
   assert(dos_last_separator(nested)==nested+5 && !dos_ends_with_separator(nested));
   assert(dos_ends_with_separator("A:\\"));
 }
 puts("Shift-JIS cell tests passed");return 0;
}
