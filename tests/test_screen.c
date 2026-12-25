#include <stdio.h>
#include <string.h>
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
 if(!is_quit_key('q') || !is_quit_key('Q') || !is_quit_key(27) || is_quit_key('n') || is_quit_key(13) || is_quit_key(0))return 1;
 if(ui_select_attr(0)!=0xA5 || ui_select_attr(1)!=0x25)return 1;
 if(ui_frame_attr(1)!=0xA1 || ui_frame_attr(0)!=0x21)return 1;
 if(ui_entry_attr(1,1,1,0)!=0xA5 || ui_entry_attr(1,0,0,1)!=0x25)return 1;
 if(ui_entry_attr(0,1,0,0)!=0xC1 || ui_entry_attr(0,0,1,0)!=0xA1 || ui_entry_attr(0,0,0,0)!=0xE1)return 1;
 if(ui_status_attr("Ready")!=0xA1 || ui_status_attr("")!=0xA1 || ui_status_attr("Copied")!=0xA1)return 1;
 if(ui_status_attr("WARNING: list limited")!=0xC1 || ui_status_attr("Delete file? Y/N")!=0xC1)return 1;
 if(ui_status_attr("Cannot open path")!=0xC1 || ui_status_attr("Copy failed")!=0xC1)return 1;
 if(cursor_offset(0,0)!=0 || cursor_offset(10,23)!=3700 || cursor_offset(79,24)!=3998)return 1;
 if(cursor_offset(-5,-1)!=0 || cursor_offset(100,40)!=3998)return 1;
 puts("screen and confirmation tests passed");return 0;
}
