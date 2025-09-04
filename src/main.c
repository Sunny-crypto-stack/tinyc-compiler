#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"
#include "parser.h"
#include "vm.h"
#include "util.h"

static char *read_file(const char *path){
  FILE *f = fopen(path,"rb");
  if(!f){ fprintf(stderr,"Cannot open %s\n", path); exit(1); }
  fseek(f,0,SEEK_END);
  long n = ftell(f);
  fseek(f,0,SEEK_SET);
  char *buf = malloc(n+1);
  if(!buf){ fprintf(stderr,"OOM\n"); exit(1); }
  fread(buf,1,n,f);
  buf[n]='\0';
  fclose(f);
  return buf;
}

static void usage(){
  fprintf(stderr,"Usage:\n");
  fprintf(stderr,"  tinyc run <source.tiny>\n");
  fprintf(stderr,"  tinyc build <source.tiny> -o out.tbc\n");
  fprintf(stderr,"  tinyc exec <out.tbc>\n");
  exit(1);
}

int main(int argc, char **argv){
  if(argc < 3) usage();
  const char *cmd = argv[1];
  if(strcmp(cmd,"run")==0){
    const char *src_path = argv[2];
    char *src = read_file(src_path);
    Parser ps; ps_init(&ps, src);
    parse_program(&ps);
    VM vm; vm_init(&vm, symtab_size(&ps.syms)+16);
    vm_exec(&vm, &ps.chunk);
    vm_free(&vm);
    ps_free(&ps);
    free(src);
    return 0;
  } else if(strcmp(cmd,"build")==0){
    const char *src_path = argv[2];
    const char *out_path = NULL;
    for(int i=3;i<argc;i++){
      if(strcmp(argv[i],"-o")==0 && i+1<argc){ out_path = argv[i+1]; i++; }
    }
    if(!out_path) usage();
    char *src = read_file(src_path);
    Parser ps; ps_init(&ps, src);
    parse_program(&ps);
    if(write_bytecode_file(out_path, &ps.chunk)!=0){
      fprintf(stderr,"Failed to write %s\n", out_path);
      return 1;
    }
    ps_free(&ps);
    free(src);
    return 0;
  } else if(strcmp(cmd,"exec")==0){
    const char *bc_path = argv[2];
    Chunk c;
    if(read_bytecode_file(bc_path, &c)!=0){
      fprintf(stderr,"Failed to read %s\n", bc_path);
      return 1;
    }
    VM vm; vm_init(&vm, 1024);
    vm_exec(&vm, &c);
    vm_free(&vm);
    chunk_free(&c);
    return 0;
  } else {
    usage();
  }
  return 0;
}
