/* 80 by 25 text cells and their attributes. */
static void save_screen(volatile unsigned short far *text,volatile unsigned short far *attr,
                        unsigned short *saved_text,unsigned short *saved_attr) {
 int i; for(i=0;i<2000;i++){saved_text[i]=text[i];saved_attr[i]=attr[i];}
}
static void restore_screen(volatile unsigned short far *text,volatile unsigned short far *attr,
                           const unsigned short *saved_text,const unsigned short *saved_attr) {
 int i; for(i=0;i<2000;i++){text[i]=saved_text[i];attr[i]=saved_attr[i];}
}
static int confirm_yes(int key) { return key=='y' || key=='Y'; }
static int is_quit_key(int key) { return key=='q' || key=='Q' || key==27; }
/* Cyan/blue palette: yellow (0xC1) is reserved strictly for warnings, errors and prompts. */
static unsigned char ui_select_attr(int scheme) { return scheme ? 0x25 : 0xA5; }
static unsigned char ui_frame_attr(int active_panel) { return active_panel ? 0xA1 : 0x21; }
static unsigned char ui_entry_attr(int selected,int marked,int is_dir,int scheme) {
 if(selected)return ui_select_attr(scheme);
 if(marked)return 0xC1;
 if(is_dir)return 0xA1;
 return 0xE1;
}
static int status_is_warning(const char *msg) {
 if(!msg || !*msg)return 0;
 if(strstr(msg,"WARNING") || strstr(msg,"Y/N") || strstr(msg,"Cannot") ||
    strstr(msg,"failed") || strstr(msg,"Invalid") || strstr(msg,"error") ||
    strstr(msg,"Error") || strstr(msg,"already exists") || strstr(msg,"too long") ||
    strstr(msg,"disabled") || strstr(msg,"incomplete") || strstr(msg,"not found") ||
    strstr(msg,"Could not") || strstr(msg,"partial"))return 1;
 return 0;
}
static unsigned char ui_status_attr(const char *msg) { return status_is_warning(msg) ? 0xC1 : 0xA1; }
/* PC-98 CRT BIOS INT 18h AH=13h expects DX = (row * 80 + col) * 2. */
static unsigned short cursor_offset(int x,int y) {
 if(x<0)x=0;
 if(x>79)x=79;
 if(y<0)y=0;
 if(y>24)y=24;
 return (unsigned short)((y*80+x)*2);
}
