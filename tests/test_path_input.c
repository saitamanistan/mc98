#include <stdio.h>
#include <string.h>
#include "../src/path_input.inc"

static int failures;
static void check(const char *input, int expected, const char *result) {
 char value[128]; int actual;
 strcpy(value, input);
 actual = normalize_path_input(value, sizeof(value));
 if (actual != expected || (expected && strcmp(value, result))) {
  fprintf(stderr, "FAIL: input [%s], actual=%d, value=[%s]\n", input, actual, value);
  failures++;
 }
}
int main(void) {
 char short_buffer[3] = "C:";
 char unterminated[3] = {'C', ':', 'X'};
 char longest[128];
 check("C", 1, "C:\\"); check("c:", 1, "c:\\");
 check("A:\\", 1, "A:\\"); check("Z:\\DIR\\FILE", 1, "Z:\\DIR\\FILE");
 check("", 0, ""); check(":", 0, ""); check("1:", 0, "");
 check("C:DIR", 0, ""); check("C:/DIR", 0, ""); check("DIR", 0, "");
 memset(longest, 'A', sizeof(longest)); longest[1] = ':'; longest[2] = '\\'; longest[127] = 0;
 if (!normalize_path_input(longest, sizeof(longest)) || strlen(longest) != 127) failures++;
 if (normalize_path_input(short_buffer, sizeof(short_buffer))) failures++;
 if (normalize_path_input(unterminated, sizeof(unterminated))) failures++;
 if (normalize_path_input(short_buffer, 0)) failures++;
 if (failures) { fprintf(stderr, "%d test(s) failed\n", failures); return 1; }
 puts("path input tests passed"); return 0;
}
