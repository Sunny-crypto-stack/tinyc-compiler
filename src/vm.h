#ifndef VM_H
#define VM_H
#include <stddef.h>
#include <stdint.h>
#include "util.h"

typedef enum {
  OP_CONST=1,
  OP_LOAD,
  OP_STORE,
  OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
  OP_EQ, OP_NEQ, OP_LT, OP_LE, OP_GT, OP_GE,
  OP_NEG, OP_NOT,
  OP_JMP,
  OP_JMP_IF_FALSE,
  OP_PRINT,
  OP_POP,
  OP_HALT
} OpCode;

typedef struct {
  I64Vec code;   // int64 bytecode (opcodes and operands)
  I64Vec consts; // constants pool (int64_t)
} Chunk;

void chunk_init(Chunk *c);
void chunk_write_op(Chunk *c, OpCode op);
void chunk_write_i64(Chunk *c, int64_t v);
size_t chunk_len(const Chunk *c);
void chunk_free(Chunk *c);

// Very tiny symbol table (string -> slot index)
typedef struct {
  StrVec names;
} Symtab;

void symtab_init(Symtab *st);
int  symtab_lookup(Symtab *st, const char *name); // -1 if not found
int  symtab_ensure(Symtab *st, const char *name); // create if missing, return slot
size_t symtab_size(Symtab *st);
void symtab_free(Symtab *st);

// VM
typedef struct {
  int64_t *stack;
  size_t sp, cap;
  int64_t *globals; // slots
  size_t globals_cap;
} VM;

void vm_init(VM *vm, size_t globals_cap);
void vm_free(VM *vm);
void vm_exec(VM *vm, const Chunk *c);

int write_bytecode_file(const char *path, const Chunk *c);
int read_bytecode_file(const char *path, Chunk *c);

#endif
