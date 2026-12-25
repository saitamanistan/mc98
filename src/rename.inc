/* Portable policy for DOS 8.3 rename; filesystem operations supplied by caller. */
/* DOS find-first reports no match as error 2 or 18. */
static int rename_find_result(unsigned rc) { if(!rc)return 1;return (rc==2 || rc==18)?0:-1; }
static int rename_upper(int c) { return c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c; }
static int rename_same(const char *a, const char *b) {
 while (*a && *b && rename_upper((unsigned char)*a)==rename_upper((unsigned char)*b)) { ++a; ++b; }
 return !*a && !*b;
}
static int rename_valid(const char *name) {
 int base=0, ext=0, dot=0, i; char stem[9]; const char *p=name;
 if (!*p) return 0;
 while (*p) {
  int c=(unsigned char)*p++;
  if (c=='.') { if (dot || !base) return 0; dot=1; continue; }
  if (c<33 || c>126 || strchr("\\/:*?\"<>|+,;=[]",c)) return 0;
  if (dot) { if (++ext>3) return 0; }
  else { if (base==8) return 0; stem[base++]=(char)rename_upper(c); }
 }
 if (dot && !ext) return 0;
 stem[base]=0;
 if (!strcmp(stem,"CON") || !strcmp(stem,"PRN") || !strcmp(stem,"AUX") || !strcmp(stem,"NUL")) return 0;
 for (i=1;i<=9;i++) { char dev[5]; sprintf(dev,"COM%d",i); if (!strcmp(stem,dev)) return 0; sprintf(dev,"LPT%d",i); if (!strcmp(stem,dev)) return 0; }
 return 1;
}
/* exists: 0 absent, 1 present, -1 unknown; never rename on unknown. */
static int rename_checked(const char *oldname,const char *newname,const char *from,const char *to,
                          int (*exists)(const char *),int (*move)(const char *,const char *)) {
 int found;
 if (!rename_valid(newname)) return 1;
 if (rename_same(oldname,newname)) return 2;
 found=exists(to); if (found>0) return 3; if (found<0) return 4;
 return move(from,to) ? 5 : 0;
}
