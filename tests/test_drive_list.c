#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/drive_list.inc"
int main(void) {
 assert(drive_probe_result(0,0)==1 && drive_probe_result(0,1)==1);
 assert(drive_probe_result(1,15)==0 && drive_probe_result(1,1)==2 && drive_probe_result(1,21)==2);
 assert(drive_step(0,0,1)==-1 && drive_step(-1,1,1)==0);
 assert(drive_step(0,1,-1)==0 && drive_step(0,26,-1)==25);
 assert(drive_step(25,26,1)==0 && drive_step(10,26,0)==10 && drive_step(26,26,1)==0);
 assert(strcmp(harderr_text(0),"Write protected")==0);
 assert(strcmp(harderr_text(2),"Drive not ready")==0);
 assert(strcmp(harderr_text(12),"General drive error")==0);
 puts("drive selection tests passed");return 0;
}
