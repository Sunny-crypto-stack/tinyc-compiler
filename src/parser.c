#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void emit_op(Parser *ps, OpCode op){ chunk_write_op(&ps->chunk, op); }
static void emit_i(Parser *ps, int64_t v){ chunk_write_i64(&ps->chunk, v); }
static int const_add(Parser *ps, int64_t v){
  i64vec_push(&ps->chunk.consts, v);
  return (int)(i64vec_len(&ps->chunk.consts)-1);
}

static void next_token(Parser *ps){
  if(ps->has_peek){
    ps->cur = ps->peek;
    ps->has_peek = 0;
  } else {
    ps->cur = lx_next(&ps->lx);
  }
}
static Token peek_token(Parser *ps){
  if(!ps->has_peek){ ps->peek = lx_next(&ps->lx); ps->has_peek=1; }
  return ps->peek;
}
static int match(Parser *ps, TokenType t){
  if(ps->cur.type==t){ next_token(ps); return 1; }
  return 0;
}
static void expect(Parser *ps, TokenType t, const char *ctx){
  if(!match(ps,t)){
    fprintf(stderr,"Parse error: expected %s in %s, got %s\n",
      tok_name(t), ctx, tok_name(ps->cur.type));
    exit(1);
  }
}

// Forward decls
static void parse_stmt(Parser *ps);
static void parse_block(Parser *ps);
static void parse_expr(Parser *ps);

void ps_init(Parser *ps, const char *src){
  lx_init(&ps->lx, src);
  ps->has_peek=0;
  next_token(ps);
  symtab_init(&ps->syms);
  chunk_init(&ps->chunk);
}
void ps_free(Parser *ps){
  symtab_free(&ps->syms);
  chunk_free(&ps->chunk);
}

// Pratt/precedence parser helpers
static void parse_unary(Parser *ps);
static void parse_primary(Parser *ps);
static void parse_multiplicative(Parser *ps);
static void parse_additive(Parser *ps);
static void parse_relational(Parser *ps);
static void parse_equality(Parser *ps);

static void parse_expr(Parser *ps){
  parse_equality(ps);
}

static void parse_equality(Parser *ps){
  parse_relational(ps);
  while(ps->cur.type==T_EQ || ps->cur.type==T_NEQ){
    TokenType op = ps->cur.type; next_token(ps);
    parse_relational(ps);
    if(op==T_EQ) emit_op(ps, OP_EQ);
    else emit_op(ps, OP_NEQ);
  }
}
static void parse_relational(Parser *ps){
  parse_additive(ps);
  while(ps->cur.type==T_LT || ps->cur.type==T_LE || ps->cur.type==T_GT || ps->cur.type==T_GE){
    TokenType op = ps->cur.type; next_token(ps);
    parse_additive(ps);
    switch(op){
      case T_LT: emit_op(ps, OP_LT); break;
      case T_LE: emit_op(ps, OP_LE); break;
      case T_GT: emit_op(ps, OP_GT); break;
      case T_GE: emit_op(ps, OP_GE); break;
      default: break;
    }
  }
}
static void parse_additive(Parser *ps){
  parse_multiplicative(ps);
  while(ps->cur.type==T_PLUS || ps->cur.type==T_MINUS){
    TokenType op = ps->cur.type; next_token(ps);
    parse_multiplicative(ps);
    if(op==T_PLUS) emit_op(ps, OP_ADD);
    else emit_op(ps, OP_SUB);
  }
}
static void parse_multiplicative(Parser *ps){
  parse_unary(ps);
  while(ps->cur.type==T_STAR || ps->cur.type==T_SLASH || ps->cur.type==T_PERCENT){
    TokenType op = ps->cur.type; next_token(ps);
    parse_unary(ps);
    if(op==T_STAR) emit_op(ps, OP_MUL);
    else if(op==T_SLASH) emit_op(ps, OP_DIV);
    else emit_op(ps, OP_MOD);
  }
}
static void parse_unary(Parser *ps){
  if(ps->cur.type==T_MINUS){ next_token(ps); parse_unary(ps); emit_op(ps, OP_NEG); return; }
  if(ps->cur.type==T_BANG){ next_token(ps); parse_unary(ps); emit_op(ps, OP_NOT); return; }
  parse_primary(ps);
}
static void parse_primary(Parser *ps){
  if(ps->cur.type==T_INT){
    int k = const_add(ps, ps->cur.ival);
    next_token(ps);
    emit_op(ps, OP_CONST); emit_i(ps, k);
    return;
  }
  if(ps->cur.type==T_IDENT){
    // may be assignment if next is '='
    Token ident = ps->cur;
    next_token(ps);
    if(ps->cur.type==T_ASSIGN){
      next_token(ps);
      parse_expr(ps);
      // store
      char name[256];
      size_t n = ident.len < 255? ident.len: 255;
      memcpy(name, ident.lexeme, n); name[n]='\0';
      int slot = symtab_ensure(&ps->syms, name);
      emit_op(ps, OP_STORE); emit_i(ps, slot);
      return;
    } else {
      // load
      char name[256];
      size_t n = ident.len < 255? ident.len: 255;
      memcpy(name, ident.lexeme, n); name[n]='\0';
      int slot = symtab_ensure(&ps->syms, name);
      emit_op(ps, OP_LOAD); emit_i(ps, slot);
      return;
    }
  }
  if(ps->cur.type==T_LPAREN){
    next_token(ps);
    parse_expr(ps);
    expect(ps, T_RPAREN, "grouping");
    return;
  }
  fprintf(stderr,"Parse error: unexpected token %s\n", tok_name(ps->cur.type));
  exit(1);
}

static void parse_let(Parser *ps){
  // let IDENT = expr ;
  expect(ps, T_LET, "let");
  if(ps->cur.type!=T_IDENT){ fprintf(stderr,"Parse error: expected identifier after let\n"); exit(1); }
  Token ident = ps->cur; next_token(ps);
  expect(ps, T_ASSIGN, "=");
  parse_expr(ps);
  char name[256];
  size_t n = ident.len < 255? ident.len: 255;
  memcpy(name, ident.lexeme, n); name[n]='\0';
  int slot = symtab_ensure(&ps->syms, name);
  emit_op(ps, OP_STORE); emit_i(ps, slot);
  expect(ps, T_SEMI, ";");
  emit_op(ps, OP_POP); // declaration discards value
}

static void parse_print(Parser *ps){
  // print ( expr ) ;
  expect(ps, T_PRINT, "print");
  expect(ps, T_LPAREN, "(");
  parse_expr(ps);
  expect(ps, T_RPAREN, ")");
  expect(ps, T_SEMI, ";");
  emit_op(ps, OP_PRINT);
}

static void parse_if(Parser *ps){
  // if (cond) { block } [else { block }]
  expect(ps, T_IF, "if");
  expect(ps, T_LPAREN, "(");
  parse_expr(ps);
  expect(ps, T_RPAREN, ")");
  // Jump if false to else
  emit_op(ps, OP_JMP_IF_FALSE); emit_i(ps, -1); // placeholder
  size_t jmp_false_idx = chunk_len(&ps->chunk)-1;
  expect(ps, T_LBRACE, "{");
  parse_block(ps);
  expect(ps, T_RBRACE, "}");
  // jump over else
  emit_op(ps, OP_JMP); emit_i(ps, -1);
  size_t jmp_end_idx = chunk_len(&ps->chunk)-1;
  // patch false to here
  i64vec_set(&ps->chunk.code, jmp_false_idx, (int64_t)chunk_len(&ps->chunk));
  if(ps->cur.type==T_ELSE){
    next_token(ps);
    expect(ps, T_LBRACE, "{");
    parse_block(ps);
    expect(ps, T_RBRACE, "}");
  }
  // patch end
  i64vec_set(&ps->chunk.code, jmp_end_idx, (int64_t)chunk_len(&ps->chunk));
}

static void parse_while(Parser *ps){
  // while (cond) { block }
  expect(ps, T_WHILE, "while");
  size_t start = chunk_len(&ps->chunk);
  expect(ps, T_LPAREN, "(");
  parse_expr(ps);
  expect(ps, T_RPAREN, ")");
  emit_op(ps, OP_JMP_IF_FALSE); emit_i(ps, -1);
  size_t jfalse = chunk_len(&ps->chunk)-1;
  expect(ps, T_LBRACE, "{");
  parse_block(ps);
  expect(ps, T_RBRACE, "}");
  // jump back
  emit_op(ps, OP_JMP); emit_i(ps, (int64_t)start);
  // patch jfalse
  i64vec_set(&ps->chunk.code, jfalse, (int64_t)chunk_len(&ps->chunk));
}

static void parse_stmt(Parser *ps){
  if(ps->cur.type==T_LET){ parse_let(ps); return; }
  if(ps->cur.type==T_PRINT){ parse_print(ps); return; }
  if(ps->cur.type==T_IF){ parse_if(ps); return; }
  if(ps->cur.type==T_WHILE){ parse_while(ps); return; }
  if(ps->cur.type==T_LBRACE){
    next_token(ps);
    parse_block(ps);
    expect(ps, T_RBRACE, "}");
    return;
  }
  // expression statement (including assignment)
  parse_expr(ps);
  expect(ps, T_SEMI, ";");
  emit_op(ps, OP_POP);
}

static void parse_block(Parser *ps){
  while(ps->cur.type!=T_RBRACE && ps->cur.type!=T_EOF){
    parse_stmt(ps);
  }
}

void parse_program(Parser *ps){
  while(ps->cur.type!=T_EOF){
    parse_stmt(ps);
  }
  emit_op(ps, OP_HALT);
}

