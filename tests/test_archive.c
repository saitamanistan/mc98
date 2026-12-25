#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/archive.inc"
int main(void) {
 assert(archive_name_kind("A.LZH")==1 && archive_name_kind("a.lHa")==1);
 assert(archive_name_kind("A.RAR")==2 && archive_name_kind("a.rAr")==2);
 assert(archive_name_kind("A.ZIP")==0 && archive_name_kind("A")==0);
 assert(archive_name_kind("A.RAR.BAK")==0 && archive_name_kind("A.")==0 && archive_name_kind("")==0);
 puts("archive extension tests passed");return 0;
}
