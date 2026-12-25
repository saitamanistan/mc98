#include <assert.h>
#include <stdio.h>
#include "../src/menu.inc"
int main(void) {
 MenuState m; m.group=0;m.item=0;
 assert(menu_step(&m,13)==101);
 assert(menu_step(&m,MENU_KEY_LEFT)==0 && m.group==4 && m.item==0);
 assert(menu_step(&m,'k')==0 && m.item==1 && menu_step(&m,13)==104);
 assert(menu_step(&m,MENU_KEY_RIGHT)==0 && m.group==0 && m.item==0);
 assert(menu_step(&m,'l')==0 && m.group==1);
 assert(menu_step(&m,'k')==0 && m.item==6 && menu_step(&m,13)==7);
 assert(menu_step(&m,'j')==0 && m.item==0 && menu_step(&m,13)==1);
 assert(menu_step(&m,'l')==0 && m.group==2 && m.item==0);
 assert(menu_step(&m,'j')==0 && menu_step(&m,13)==9);
 assert(menu_step(&m,27)==-1);
 assert(menu_step(&m,'?')==0 && m.group==2 && m.item==1);
 puts("menu navigation tests passed"); return 0;
}
