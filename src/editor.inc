static int tool_has_separator(const char *s) {
 if(!s)return 0;
 for(;*s;s++)if(*s=='\\' || *s=='/' || *s==':')return 1;
 return 0;
}
static int tool_path_join(char *out,unsigned cap,const char *dir,const char *name) {
 unsigned dlen,nlen;
 int need_sep=0;
 if(!out || !cap || !name || !*name)return 0;
 dlen=dir?(unsigned)strlen(dir):0;
 nlen=(unsigned)strlen(name);
 if(dlen>0 && dir[dlen-1]!='\\' && dir[dlen-1]!='/' && dir[dlen-1]!=':')need_sep=1;
 if(dlen+(unsigned)need_sep+nlen+1>cap)return 0;
 if(dlen)memcpy(out,dir,dlen);
 if(need_sep)out[dlen++]='\\';
 memcpy(out+dlen,name,nlen+1);
 return 1;
}
/* Advance *cursor across semicolon-separated PATH entries, skipping empty items. */
static int tool_next_path_dir(const char **cursor,char *out,unsigned cap) {
 const char *p,*start;
 unsigned len;
 if(!cursor || !*cursor || !out || !cap)return 0;
 p=*cursor;
 while(*p==';' || *p==' ' || *p=='\t')p++;
 if(!*p){*cursor=p;return 0;}
 start=p;
 while(*p && *p!=';')p++;
 len=(unsigned)(p-start);
 while(len>0 && (start[len-1]==' ' || start[len-1]=='\t'))len--;
 *cursor=(*p==';')?p+1:p;
 if(!len || len+1>cap)return 0;
 memcpy(out,start,len);
 out[len]=0;
 return 1;
}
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
