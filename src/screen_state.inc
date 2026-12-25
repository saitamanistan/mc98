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
