/* Keys above 0xff represent decoded PC-98 left/right scan codes. */
#define MENU_KEY_LEFT 0x23b
#define MENU_KEY_RIGHT 0x23c
#define MENU_GROUPS 5
#define MENU_CANCEL 0
static const int menu_counts[MENU_GROUPS]={2,7,3,3,2};
static const int menu_actions[MENU_GROUPS][7]={
 {101,102,0,0,0,0,0}, {1,2,3,4,5,6,7}, {8,9,10,0,0,0,0},
 {11,12,13,0,0,0,0}, {103,104,0,0,0,0,0}
};
typedef struct { int group,item; } MenuState;
static int menu_step(MenuState *state,int key) {
 if(key==27)return -1;
 if(key==13)return menu_actions[state->group][state->item];
 if(key==MENU_KEY_LEFT || key=='h' || key=='H') {state->group=(state->group+MENU_GROUPS-1)%MENU_GROUPS;state->item=0;}
 else if(key==MENU_KEY_RIGHT || key=='l' || key=='L') {state->group=(state->group+1)%MENU_GROUPS;state->item=0;}
 else if(key=='k' || key=='K')state->item=(state->item+menu_counts[state->group]-1)%menu_counts[state->group];
 else if(key=='j' || key=='J')state->item=(state->item+1)%menu_counts[state->group];
 return MENU_CANCEL;
}
