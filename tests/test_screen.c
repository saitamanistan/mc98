#include <stdio.h>
#define far
#include "../src/screen_state.inc"
int main(void) {
 unsigned short text[2000],attr[2000],saved_text[2000],saved_attr[2000];
 int i;
 for(i=0;i<2000;i++){text[i]=(unsigned short)(i+123);attr[i]=(unsigned short)(i^0x55aa);}
 save_screen(text,attr,saved_text,saved_attr);
 for(i=0;i<2000;i++){text[i]=0;attr[i]=0;}
 restore_screen(text,attr,saved_text,saved_attr);
 for(i=0;i<2000;i++)if(text[i]!=(unsigned short)(i+123) || attr[i]!=(unsigned short)(i^0x55aa))return 1;
 if(!confirm_yes('y') || !confirm_yes('Y') || confirm_yes('n') || confirm_yes(27) || confirm_yes(13) || confirm_yes(0))return 1;
 puts("screen and confirmation tests passed");return 0;
}
