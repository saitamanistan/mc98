/* Normalize drive shorthand in place; reject relative or malformed paths. */
static int normalize_path_input(char *path, unsigned capacity) {
 unsigned n = 0; char drive;
 if (!capacity) return 0;
 while (n < capacity && path[n]) n++;
 if (n == capacity || n == 0) return 0;
 drive = path[0];
 if (!((drive >= 'A' && drive <= 'Z') || (drive >= 'a' && drive <= 'z'))) return 0;
 if (n == 1 || (n == 2 && path[1] == ':')) {
  if (capacity < 4) return 0;
  path[1] = ':'; path[2] = '\\'; path[3] = 0;
  return 1;
 }
 return n >= 3 && path[1] == ':' && path[2] == '\\';
}
