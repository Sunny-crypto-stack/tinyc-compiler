#include "util.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static void *xrealloc(void *p, size_t n) {
  void *q = realloc(p, n);
  if (!q) { fprintf(stderr, "Out of memory\n"); exit(1); }
  return q;
}

void ivec_init(IntVec *v){ v->data=NULL; v->len=0; v->cap=0; }
void ivec_push(IntVec *v,int x){
  if(v->len==v->cap){ v->cap=v->cap? v->cap*2:16; v->data=xrealloc(v->data, v->cap*sizeof(int)); }
  v->data[v->len++]=x;
}
int ivec_get(const IntVec *v,size_t i){ return v->data[i]; }
void ivec_set(IntVec *v,size_t i,int x){ v->data[i]=x; }
size_t ivec_len(const IntVec *v){ return v->len; }
void ivec_free(IntVec *v){ free(v->data); v->data=NULL; v->len=v->cap=0; }

void i64vec_init(I64Vec *v){ v->data=NULL; v->len=0; v->cap=0; }
void i64vec_push(I64Vec *v,int64_t x){
  if(v->len==v->cap){ v->cap=v->cap? v->cap*2:16; v->data=xrealloc(v->data, v->cap*sizeof(int64_t)); }
  v->data[v->len++]=x;
}
int64_t i64vec_get(const I64Vec *v,size_t i){ return v->data[i]; }
void i64vec_set(I64Vec *v,size_t i,int64_t x){ v->data[i]=x; }
size_t i64vec_len(const I64Vec *v){ return v->len; }
void i64vec_free(I64Vec *v){ free(v->data); v->data=NULL; v->len=v->cap=0; }

void svec_init(StrVec *v){ v->data=NULL; v->len=0; v->cap=0; }
void svec_push(StrVec *v,const char *s){
  if(v->len==v->cap){ v->cap=v->cap? v->cap*2:16; v->data=xrealloc(v->data, v->cap*sizeof(char*)); }
  v->data[v->len++]=u_strdup(s);
}
const char *svec_get(const StrVec *v,size_t i){ return v->data[i]; }
size_t svec_len(const StrVec *v){ return v->len; }
void svec_free(StrVec *v){
  if(v->data){
    for(size_t i=0;i<v->len;i++) free(v->data[i]);
  }
  free(v->data); v->data=NULL; v->len=v->cap=0;
}

char *u_strdup(const char *s){
  size_t n=strlen(s);
  char *p=malloc(n+1);
  if(!p){ fprintf(stderr,"OOM\n"); exit(1); }
  memcpy(p,s,n+1);
  return p;
}

int u_streq(const char *a,const char *b){
  return strcmp(a,b)==0;
}
