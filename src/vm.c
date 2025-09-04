#include "vm.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

void chunk_init(Chunk *c){ i64vec_init(&c->code); i64vec_init(&c->consts); }
void chunk_write_op(Chunk *c, OpCode op){ i64vec_push(&c->code, (int64_t)op); }
void chunk_write_i64(Chunk *c, int64_t v){ i64vec_push(&c->code, v); }
size_t chunk_len(const Chunk *c){ return i64vec_len(&c->code); }
void chunk_free(Chunk *c){ i64vec_free(&c->code); i64vec_free(&c->consts); }

void symtab_init(Symtab *st){ svec_init(&st->names); }
int symtab_lookup(Symtab *st, const char *name){
  for(size_t i=0;i<svec_len(&st->names);i++){
    if(strcmp(svec_get(&st->names,i), name)==0) return (int)i;
  }
  return -1;
}
int symtab_ensure(Symtab *st, const char *name){
  int idx = symtab_lookup(st, name);
  if(idx>=0) return idx;
  svec_push(&st->names, name);
  return (int)(svec_len(&st->names)-1);
}
size_t symtab_size(Symtab *st){ return svec_len(&st->names); }
void symtab_free(Symtab *st){ svec_free(&st->names); }

static void push(VM *vm, int64_t v){
  if(vm->sp==vm->cap){
    vm->cap = vm->cap? vm->cap*2: 256;
    vm->stack = realloc(vm->stack, vm->cap*sizeof(int64_t));
    if(!vm->stack){ fprintf(stderr,"OOM stack\n"); exit(1); }
  }
  vm->stack[vm->sp++] = v;
}
static int64_t pop(VM *vm){
  if(vm->sp==0){ fprintf(stderr,"VM stack underflow\n"); exit(1); }
  return vm->stack[--vm->sp];
}

void vm_init(VM *vm, size_t globals_cap){
  vm->stack=NULL; vm->sp=0; vm->cap=0;
  vm->globals_cap = globals_cap? globals_cap: 1024;
  vm->globals = calloc(vm->globals_cap, sizeof(int64_t));
  if(!vm->globals){ fprintf(stderr,"OOM globals\n"); exit(1); }
}
void vm_free(VM *vm){
  free(vm->stack);
  free(vm->globals);
}

void vm_exec(VM *vm, const Chunk *c){
  size_t ip=0;
  while(ip < i64vec_len(&c->code)){
    OpCode op = (OpCode)i64vec_get(&c->code, ip++);
    switch(op){
      case OP_CONST: {
        int64_t kidx = i64vec_get(&c->code, ip++);
        push(vm, i64vec_get(&c->consts, (size_t)kidx));
        break;
      }
      case OP_LOAD: {
        int64_t slot = i64vec_get(&c->code, ip++);
        if(slot<0 || (size_t)slot>=vm->globals_cap){ fprintf(stderr,"LOAD invalid slot\n"); exit(1); }
        push(vm, vm->globals[slot]);
        break;
      }
      case OP_STORE: {
        int64_t slot = i64vec_get(&c->code, ip++);
        int64_t v = pop(vm);
        if(slot<0 || (size_t)slot>=vm->globals_cap){ fprintf(stderr,"STORE invalid slot\n"); exit(1); }
        vm->globals[slot] = v;
        push(vm, v); // expression value
        break;
      }
      case OP_ADD: { int64_t b=pop(vm), a=pop(vm); push(vm, a+b); break; }
      case OP_SUB: { int64_t b=pop(vm), a=pop(vm); push(vm, a-b); break; }
      case OP_MUL: { int64_t b=pop(vm), a=pop(vm); push(vm, a*b); break; }
      case OP_DIV: { int64_t b=pop(vm), a=pop(vm); push(vm, b==0?0:a/b); break; }
      case OP_MOD: { int64_t b=pop(vm), a=pop(vm); push(vm, b==0?0:a%b); break; }
      case OP_EQ:  { int64_t b=pop(vm), a=pop(vm); push(vm, a==b); break; }
      case OP_NEQ: { int64_t b=pop(vm), a=pop(vm); push(vm, a!=b); break; }
      case OP_LT:  { int64_t b=pop(vm), a=pop(vm); push(vm, a<b); break; }
      case OP_LE:  { int64_t b=pop(vm), a=pop(vm); push(vm, a<=b); break; }
      case OP_GT:  { int64_t b=pop(vm), a=pop(vm); push(vm, a>b); break; }
      case OP_GE:  { int64_t b=pop(vm), a=pop(vm); push(vm, a>=b); break; }
      case OP_NEG: { int64_t a=pop(vm); push(vm, -a); break; }
      case OP_NOT: { int64_t a=pop(vm); push(vm, a?0:1); break; }
      case OP_JMP: {
        int64_t addr = i64vec_get(&c->code, ip++);
        ip = (size_t)addr;
        break;
      }
      case OP_JMP_IF_FALSE: {
        int64_t addr = i64vec_get(&c->code, ip++);
        int64_t cond = pop(vm);
        if(!cond) ip = (size_t)addr;
        break;
      }
      case OP_PRINT: {
        int64_t v = pop(vm);
        printf("%lld\n", (long long)v);
        break;
      }
      case OP_POP: { (void)pop(vm); break; }
      case OP_HALT: return;
      default:
        fprintf(stderr,"Unknown opcode: %d\n", op);
        return;
    }
  }
}

int write_bytecode_file(const char *path, const Chunk *c){
  FILE *f = fopen(path, "wb");
  if(!f) return -1;
  // very simple format: [Nconsts][consts...][Ncode][code...]
  uint64_t nconsts = (uint64_t)i64vec_len(&c->consts);
  uint64_t ncode = (uint64_t)i64vec_len(&c->code);
  fwrite(&nconsts, sizeof(uint64_t), 1, f);
  fwrite(c->consts.data, sizeof(int64_t), nconsts, f);
  fwrite(&ncode, sizeof(uint64_t), 1, f);
  fwrite(c->code.data, sizeof(int64_t), ncode, f);
  fclose(f);
  return 0;
}

int read_bytecode_file(const char *path, Chunk *c){
  FILE *f = fopen(path, "rb");
  if(!f) return -1;
  chunk_init(c);
  uint64_t nconsts=0, ncode=0;
  if(fread(&nconsts, sizeof(uint64_t), 1, f)!=1){ fclose(f); return -1; }
  for(uint64_t i=0;i<nconsts;i++){
    int64_t v=0; if(fread(&v,sizeof(int64_t),1,f)!=1){ fclose(f); return -1; }
    i64vec_push(&c->consts, v);
  }
  if(fread(&ncode, sizeof(uint64_t), 1, f)!=1){ fclose(f); return -1; }
  for(uint64_t i=0;i<ncode;i++){
    int64_t v=0; if(fread(&v,sizeof(int64_t),1,f)!=1){ fclose(f); return -1; }
    i64vec_push(&c->code, v);
  }
  fclose(f);
  return 0;
}
