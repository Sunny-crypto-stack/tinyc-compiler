#include "lexer.h"
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

static int is_ident_start(int c){ return isalpha(c) || c=='_'; }
static int is_ident_char(int c){ return isalnum(c) || c=='_'; }

static Token make_token(TokenType t, const char *s, size_t len){
  Token tk; tk.type=t; tk.lexeme=s; tk.len=len; tk.ival=0; return tk;
}

static Token make_int(const char *s,size_t len,long long v){
  Token tk; tk.type=T_INT; tk.lexeme=s; tk.len=len; tk.ival=v; return tk;
}

static void skip_ws(Lexer *lx){
  while(lx->pos<lx->len){
    char c = lx->src[lx->pos];
    if(c=='/' && lx->pos+1<lx->len && lx->src[lx->pos+1]=='/'){
      // line comment
      lx->pos+=2;
      while(lx->pos<lx->len && lx->src[lx->pos]!='\n') lx->pos++;
      continue;
    }
    if(isspace((unsigned char)c)){ lx->pos++; continue; }
    break;
  }
}

static Token keyword_or_ident(const char *s, size_t n){
  if(n==3 && strncmp(s,"let",3)==0) return make_token(T_LET,s,n);
  if(n==5 && strncmp(s,"print",5)==0) return make_token(T_PRINT,s,n);
  if(n==2 && strncmp(s,"if",2)==0) return make_token(T_IF,s,n);
  if(n==4 && strncmp(s,"else",4)==0) return make_token(T_ELSE,s,n);
  if(n==5 && strncmp(s,"while",5)==0) return make_token(T_WHILE,s,n);
  return make_token(T_IDENT,s,n);
}

void lx_init(Lexer *lx, const char *src){
  lx->src=src; lx->pos=0; lx->len=strlen(src);
}

Token lx_next(Lexer *lx){
  skip_ws(lx);
  if(lx->pos>=lx->len) return make_token(T_EOF, lx->src+lx->pos, 0);
  const char *s = lx->src + lx->pos;
  char c = *s;
  // two-char ops
  if(c=='=' && lx->pos+1<lx->len && lx->src[lx->pos+1]=='='){ lx->pos+=2; return make_token(T_EQ,s,2); }
  if(c=='!' && lx->pos+1<lx->len && lx->src[lx->pos+1]=='='){ lx->pos+=2; return make_token(T_NEQ,s,2); }
  if(c=='<' && lx->pos+1<lx->len && lx->src[lx->pos+1]=='='){ lx->pos+=2; return make_token(T_LE,s,2); }
  if(c=='>' && lx->pos+1<lx->len && lx->src[lx->pos+1]=='='){ lx->pos+=2; return make_token(T_GE,s,2); }

  // one-char
  switch(c){
    case '+': lx->pos++; return make_token(T_PLUS,s,1);
    case '-': lx->pos++; return make_token(T_MINUS,s,1);
    case '*': lx->pos++; return make_token(T_STAR,s,1);
    case '/': lx->pos++; return make_token(T_SLASH,s,1);
    case '%': lx->pos++; return make_token(T_PERCENT,s,1);
    case '=': lx->pos++; return make_token(T_ASSIGN,s,1);
    case '!': lx->pos++; return make_token(T_BANG,s,1);
    case '(': lx->pos++; return make_token(T_LPAREN,s,1);
    case ')': lx->pos++; return make_token(T_RPAREN,s,1);
    case '{': lx->pos++; return make_token(T_LBRACE,s,1);
    case '}': lx->pos++; return make_token(T_RBRACE,s,1);
    case ';': lx->pos++; return make_token(T_SEMI,s,1);
    case ',': lx->pos++; return make_token(T_COMMA,s,1);
    case '<': lx->pos++; return make_token(T_LT,s,1);
    case '>': lx->pos++; return make_token(T_GT,s,1);
    default: break;
  }

  if(isdigit((unsigned char)c)){
    size_t i=0; long long v=0;
    while(lx->pos+i<lx->len && isdigit((unsigned char)lx->src[lx->pos+i])){
      v = v*10 + (lx->src[lx->pos+i]-'0');
      i++;
    }
    lx->pos+=i;
    return make_int(s,i,v);
  }

  if(is_ident_start((unsigned char)c)){
    size_t i=0;
    while(lx->pos+i<lx->len && is_ident_char((unsigned char)lx->src[lx->pos+i])) i++;
    Token t = keyword_or_ident(s,i);
    lx->pos+=i;
    return t;
  }

  fprintf(stderr,"Lexer error near: '%c'\n", c);
  lx->pos++;
  return make_token(T_EOF, s, 1);
}

static Token peeked;
static int has_peeked=0;
Token lx_peek(Lexer *lx){
  if(!has_peeked){ peeked = lx_next(lx); has_peeked=1; }
  return peeked;
}
const char *tok_name(TokenType t){
  switch(t){
    case T_EOF: return "EOF";
    case T_INT: return "INT";
    case T_IDENT: return "IDENT";
    case T_LET: return "let";
    case T_PRINT: return "print";
    case T_IF: return "if";
    case T_ELSE: return "else";
    case T_WHILE: return "while";
    case T_EQ: return "==";
    case T_NEQ: return "!=";
    case T_LT: return "<";
    case T_LE: return "<=";
    case T_GT: return ">";
    case T_GE: return ">=";
    case T_PLUS: return "+";
    case T_MINUS: return "-";
    case T_STAR: return "*";
    case T_SLASH: return "/";
    case T_PERCENT: return "%";
    case T_ASSIGN: return "=";
    case T_BANG: return "!";
    case T_LPAREN: return "(";
    case T_RPAREN: return ")";
    case T_LBRACE: return "{";
    case T_RBRACE: return "}";
    case T_SEMI: return ";";
    case T_COMMA: return ",";
  }
  return "?";
}
