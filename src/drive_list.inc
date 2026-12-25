/* DOS IOCTL 4408h: invalid drive 0x0f is absent, other errors are unknown. */
static int drive_probe_result(int carry,unsigned code) {
 if(!carry)return 1;
 return code==15?0:2;
}
static int drive_step(int selected,int count,int delta) {
 if(count<=0)return -1;
 if(selected<0 || selected>=count)return 0;
 if(delta<0)return (selected+count-1)%count;
 if(delta>0)return (selected+1)%count;
 return selected;
}
