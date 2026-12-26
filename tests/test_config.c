#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/config.inc"
int main(void) {
 Mc98Config cfg;
 char path[64],longline[240];
 FILE *f;
 const char *tmp="/tmp/mc98_test_config.ini";
 int i;

 config_defaults(&cfg);
 assert(cfg.color_scheme==0 && cfg.single_panel==0 && cfg.sort_mode==0);
 assert(cfg.editor[0]==0 && cfg.lha[0]==0 && cfg.rar[0]==0);

 /* Missing file keeps defaults and returns 0. */
 assert(!config_load_file(&cfg,"/tmp/mc98_nonexistent_config.ini"));
 assert(cfg.color_scheme==0 && cfg.single_panel==0 && cfg.sort_mode==0);

 /* Template creation writes a valid default MC98.INI that reloads cleanly. */
 assert(config_write_template(tmp));
 assert(config_load_file(&cfg,tmp));
 assert(cfg.color_scheme==0 && cfg.single_panel==0 && cfg.sort_mode==0);
 assert(cfg.editor[0]==0 && cfg.lha[0]==0 && cfg.rar[0]==0);
 remove(tmp);

 /* Full valid file with comments, CRLF, whitespace, mixed case, unknown key. */
 f=fopen(tmp,"wb");assert(f);
 fputs("; comment line\r\n",f);
 fputs("# hash comment\r\n",f);
 fputs("  color = blue  \r\n",f);
 fputs("Mode=SINGLE\r\n",f);
 fputs("SORT = date\r\n",f);
 fputs("order=DESC\r\n",f);
 fputs("editor = C:\\TOOLS\\VZ.COM \r\n",f);
 fputs("lha = A:\\LHA.EXE\r\n",f);
 fputs("RAR=A:\\RAR.EXE\r\n",f);
 fputs("UNKNOWN_KEY=123\r\n",f);
 fputs("MALFORMED_LINE\r\n",f);
 fputs("COLOR=INVALID\r\n",f);
 fputs("MODE=INVALID\r\n",f);
 fclose(f);

 assert(config_load_file(&cfg,tmp));
 assert(cfg.color_scheme==1);
 assert(cfg.single_panel==1);
 assert(cfg.sort_mode==5); /* date (2)*2 + desc (1) */
 assert(strcmp(cfg.editor,"C:\\TOOLS\\VZ.COM")==0);
 assert(strcmp(cfg.lha,"A:\\LHA.EXE")==0);
 assert(strcmp(cfg.rar,"A:\\RAR.EXE")==0);
 remove(tmp);

 /* Long value is truncated safely within CONFIG_PATH_CAP. */
 strcpy(longline,"EDITOR=");
 for(i=0;i<200;i++)longline[7+i]='X';
 longline[207]=0;
 config_parse_line(&cfg,longline);
 assert(strlen(cfg.editor)==CONFIG_PATH_CAP-1);

 /* argv[0] directory extraction. */
 assert(config_ini_path(path,sizeof(path),"A:\\BIN\\MC98.EXE") && strcmp(path,"A:\\BIN\\MC98.INI")==0);
 assert(config_ini_path(path,sizeof(path),"C:MC98.EXE") && strcmp(path,"C:MC98.INI")==0);
 assert(config_ini_path(path,sizeof(path),"MC98.EXE") && strcmp(path,"MC98.INI")==0);
 assert(config_ini_path(path,sizeof(path),0) && strcmp(path,"MC98.INI")==0);
 assert(!config_ini_path(path,5,"A:\\MC98.EXE"));

 /* Deferred exit write policy: write template only when path is valid and INI was missing. */
 assert(config_should_write_on_exit(1,0)==1);
 assert(config_should_write_on_exit(1,1)==0);
 assert(config_should_write_on_exit(0,0)==0);
 assert(config_should_write_on_exit(0,1)==0);

 puts("config INI tests passed");
 return 0;
}
