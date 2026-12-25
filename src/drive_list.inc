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
/* Map DOS INT 24h low-byte critical error codes to concise user messages. */
static const char *harderr_text(unsigned code) {
 switch(code & 0xFFu){
 case 0: return "Write protected";
 case 1: return "Unknown unit";
 case 2: return "Drive not ready";
 case 4: return "CRC error";
 case 6: return "Seek error";
 case 7: return "Unknown media";
 case 8: return "Sector not found";
 case 10: return "Write fault";
 case 11: return "Read fault";
 default: return "General drive error";
 }
}
