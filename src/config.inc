/* Lightweight MC98.INI parser (C89, no dynamic allocation). */
#define CONFIG_PATH_CAP 128
typedef struct {
 int color_scheme;
 int single_panel;
 int sort_field;  /* 0=name, 1=size, 2=date */
 int sort_desc;   /* 0=asc, 1=desc */
 int sort_mode;   /* sort_field*2 + sort_desc */
 char editor[CONFIG_PATH_CAP];
 char lha[CONFIG_PATH_CAP];
 char rar[CONFIG_PATH_CAP];
} Mc98Config;
static void config_defaults(Mc98Config *cfg) {
 cfg->color_scheme=0;
 cfg->single_panel=0;
 cfg->sort_field=0;
 cfg->sort_desc=0;
 cfg->sort_mode=0;
 cfg->editor[0]=0;
 cfg->lha[0]=0;
 cfg->rar[0]=0;
}
static int config_ieq(const char *a,const char *b) {
 while(*a && *b){
  int x=(unsigned char)*a++,y=(unsigned char)*b++;
  if(x>='a' && x<='z')x-=32;
  if(y>='a' && y<='z')y-=32;
  if(x!=y)return 0;
 }
 return !*a && !*b;
}
static char *config_trim(char *s) {
 char *end;
 while(*s==' ' || *s=='\t' || *s=='\r' || *s=='\n')s++;
 end=s+strlen(s);
 while(end>s && (end[-1]==' ' || end[-1]=='\t' || end[-1]=='\r' || end[-1]=='\n'))*--end=0;
 return s;
}
static void config_copy(char *dst,unsigned cap,const char *src) {
 unsigned n;
 if(!cap)return;
 n=(unsigned)strlen(src);
 if(n>=cap)n=cap-1;
 memcpy(dst,src,n);
 dst[n]=0;
}
static void config_parse_line(Mc98Config *cfg,const char *raw) {
 char buf[256],*p,*eq,*val;
 if(!cfg || !raw)return;
 config_copy(buf,sizeof(buf),raw);
 p=config_trim(buf);
 if(!*p || *p==';' || *p=='#' || *p=='[')return;
 eq=strchr(p,'=');
 if(!eq)return;
 *eq=0;
 p=config_trim(p);
 val=config_trim(eq+1);
 if(config_ieq(p,"COLOR")){
  if(config_ieq(val,"CYAN"))cfg->color_scheme=0;
  else if(config_ieq(val,"BLUE"))cfg->color_scheme=1;
 } else if(config_ieq(p,"MODE")){
  if(config_ieq(val,"DUAL"))cfg->single_panel=0;
  else if(config_ieq(val,"SINGLE"))cfg->single_panel=1;
 } else if(config_ieq(p,"SORT")){
  if(config_ieq(val,"NAME"))cfg->sort_field=0;
  else if(config_ieq(val,"SIZE"))cfg->sort_field=1;
  else if(config_ieq(val,"DATE"))cfg->sort_field=2;
  cfg->sort_mode=cfg->sort_field*2+cfg->sort_desc;
 } else if(config_ieq(p,"ORDER")){
  if(config_ieq(val,"ASC"))cfg->sort_desc=0;
  else if(config_ieq(val,"DESC"))cfg->sort_desc=1;
  cfg->sort_mode=cfg->sort_field*2+cfg->sort_desc;
 } else if(config_ieq(p,"EDITOR")){
  config_copy(cfg->editor,CONFIG_PATH_CAP,val);
 } else if(config_ieq(p,"LHA")){
  config_copy(cfg->lha,CONFIG_PATH_CAP,val);
 } else if(config_ieq(p,"RAR")){
  config_copy(cfg->rar,CONFIG_PATH_CAP,val);
 }
}
static int config_load_file(Mc98Config *cfg,const char *path) {
 FILE *f;
 char line[256];
 if(!cfg || !path || !*path)return 0;
 f=fopen(path,"r");
 if(!f)return 0;
 while(fgets(line,sizeof(line),f))config_parse_line(cfg,line);
 fclose(f);
 return 1;
}
static int config_write_template(const char *path) {
 FILE *f;
 if(!path || !*path)return 0;
 f=fopen(path,"wb");
 if(!f)return 0;
 fputs("; MC98 configuration file\r\n",f);
 fputs("; Placed in the same directory as MC98.EXE\r\n",f);
 fputs("\r\n",f);
 fputs("; Color scheme: CYAN or BLUE\r\n",f);
 fputs("COLOR=CYAN\r\n",f);
 fputs("\r\n",f);
 fputs("; Panel mode: DUAL or SINGLE\r\n",f);
 fputs("MODE=DUAL\r\n",f);
 fputs("\r\n",f);
 fputs("; Initial sort: NAME, SIZE, or DATE / ASC or DESC\r\n",f);
 fputs("SORT=NAME\r\n",f);
 fputs("ORDER=ASC\r\n",f);
 fputs("\r\n",f);
 fputs("; External tools (optional; MC98_EDITOR env var overrides EDITOR)\r\n",f);
 fputs(";EDITOR=C:\\TOOLS\\VZ.COM\r\n",f);
 fputs(";LHA=C:\\TOOLS\\LHA.EXE\r\n",f);
 fputs(";RAR=C:\\TOOLS\\RAR.EXE\r\n",f);
 return fclose(f)==0;
}
static int config_should_write_on_exit(int has_path,int loaded) {
 return has_path && !loaded;
}
static int config_ini_path(char *out,unsigned cap,const char *argv0) {
 const char *last=0,*p;
 unsigned dirlen;
 if(!out || cap<9)return 0;
 if(!argv0 || !*argv0){strcpy(out,"MC98.INI");return 1;}
 for(p=argv0;*p;p++)if(*p=='\\' || *p=='/' || *p==':')last=p;
 if(!last){strcpy(out,"MC98.INI");return 1;}
 dirlen=(unsigned)(last-argv0+1);
 if(dirlen+9>cap)return 0;
 memcpy(out,argv0,dirlen);
 strcpy(out+dirlen,"MC98.INI");
 return 1;
}
