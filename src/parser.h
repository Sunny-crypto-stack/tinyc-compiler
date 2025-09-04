#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"
#include "vm.h"

typedef struct {
  Lexer lx;
  Token cur;
  Token peek;
  int has_peek;
  Symtab syms;
  Chunk chunk;
} Parser;

void ps_init(Parser *ps, const char *src);
void ps_free(Parser *ps);
void parse_program(Parser *ps);

#endif
