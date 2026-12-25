/* Portable copy state machine; callbacks use errno on failure. */
typedef struct { int stage,error,cleanup; } CopyResult;
typedef struct {
 int (*open_source)(const char *,void *);
 int (*create_dest)(const char *,void *);
 int (*read_data)(int,char *,int,void *);
 int (*write_data)(int,const char *,int,void *);
 int (*close_file)(int,void *);
 int (*remove_dest)(const char *,void *);
 void *context;
} CopyOps;
/* stage 0 success; 1 source, 2 destination, 3 read, 4 write, 5 close, 6 memory.
   cleanup 0 not needed, 1 removed, 2 removal failed. */
static int copy_errno(void) { return errno ? errno : EIO; }
static CopyResult copy_stream(const char *source,const char *dest,char *buffer,int size,const CopyOps *ops) {
 CopyResult result;int in,out,n,w;result.stage=result.error=result.cleanup=0;
 errno=0;in=ops->open_source(source,ops->context);
 if(in<0){result.stage=1;result.error=copy_errno();return result;}
 errno=0;out=ops->create_dest(dest,ops->context);
 if(out<0){result.stage=2;result.error=copy_errno();ops->close_file(in,ops->context);return result;}
 for(;;){
  errno=0;n=ops->read_data(in,buffer,size,ops->context);
  if(n<0){result.stage=3;result.error=copy_errno();break;}
  if(!n)break;
  errno=0;w=ops->write_data(out,buffer,n,ops->context);
  if(w!=n){result.stage=4;result.error=w<0?copy_errno():ENOSPC;break;}
 }
 errno=0;if(ops->close_file(out,ops->context) && !result.stage){result.stage=5;result.error=copy_errno();}
 errno=0;if(ops->close_file(in,ops->context) && !result.stage){result.stage=5;result.error=copy_errno();}
 if(result.stage)result.cleanup=ops->remove_dest(dest,ops->context)?2:1;
 return result;
}
static const char *copy_error_text(int error) {
 if(error==EEXIST)return "destination exists";
 if(error==ENOSPC)return "disk full";
 if(error==EACCES || error==EROFS)return "access denied/read-only";
 if(error==ENOENT)return "path not found";
 if(error==ENOMEM)return "out of memory";
 return "I/O error";
}
