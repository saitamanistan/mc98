/* Return 1 found, 0 no default editor, 2 invalid/missing explicit setting. */
static int editor_resolve(const char *setting,int (*find)(const char *,char *,unsigned),char *out,unsigned cap) {
 if(!cap)return 2;
 out[0]=0;
 if(setting && *setting){
  if(strlen(setting)>=260 || !find(setting,out,cap)){out[0]=0;return 2;}
  return 1;
 }
 if(find("VZ.EXE",out,cap) || find("VZ.COM",out,cap))return 1;
 out[0]=0;return 0;
}
