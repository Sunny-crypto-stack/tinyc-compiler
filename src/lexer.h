#ifndef LEXER_H
#define LEXER_H
#include <stddef.h>

typedef enum {
  T_EOF=0,
  T_INT, T_IDENT,
  T_LET, T_PRINT, T_IF, T_ELSE, T_WHILE,

  T_EQ, T_NEQ, T_LT, T_LE, T_GT, T_GE,
  T_PLUS, T_MINUS, T_STAR, T_SLASH, T_PERCENT,
  T_ASSIGN, // '='
  T_BANG,   // '!'
  T_LPAREN, T_RPAREN,
  T_LBRACE, T_RBRACE,
  T_SEMI, T_COMMA
} TokenType;

typedef struct {
  TokenType type;
  const char *lexeme; // pointer into input
  size_t len;
  long long ival; // if T_INT
} Token;

typedef struct {
  const char *src;
  size_t pos;
  size_t len;
} Lexer;

void lx_init(Lexer *lx, const char *src);
Token lx_next(Lexer *lx);
Token lx_peek(Lexer *lx);
const char *tok_name(TokenType t);

#endif
