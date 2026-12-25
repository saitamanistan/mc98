static int archive_ext_equal(const char *a,const char *b) {
 while(*a && *b){int x=(unsigned char)*a++,y=(unsigned char)*b++;if(x>='a'&&x<='z')x-=32;if(y>='a'&&y<='z')y-=32;if(x!=y)return 0;}
 return !*a && !*b;
}
static int archive_name_kind(const char *name) {
 const char *ext=strrchr(name,'.');
 if(!ext)return 0;
 if(archive_ext_equal(ext,".LZH") || archive_ext_equal(ext,".LHA"))return 1;
 if(archive_ext_equal(ext,".RAR"))return 2;
 return 0;
}
