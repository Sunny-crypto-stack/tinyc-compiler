#ifndef UTIL_H
#define UTIL_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
  int *data;
  size_t len;
  size_t cap;
} IntVec;

typedef struct {
  int64_t *data;
  size_t len;
  size_t cap;
} I64Vec;

typedef struct {
  char **data;
  size_t len;
  size_t cap;
} StrVec;

void ivec_init(IntVec *v);
void ivec_push(IntVec *v, int x);
int  ivec_get(const IntVec *v, size_t i);
void ivec_set(IntVec *v, size_t i, int x);
size_t ivec_len(const IntVec *v);
void ivec_free(IntVec *v);

void i64vec_init(I64Vec *v);
void i64vec_push(I64Vec *v, int64_t x);
int64_t i64vec_get(const I64Vec *v, size_t i);
void i64vec_set(I64Vec *v, size_t i, int64_t x);
size_t i64vec_len(const I64Vec *v);
void i64vec_free(I64Vec *v);

void svec_init(StrVec *v);
void svec_push(StrVec *v, const char *s);
const char *svec_get(const StrVec *v, size_t i);
size_t svec_len(const StrVec *v);
void svec_free(StrVec *v);

char *u_strdup(const char *s);
int   u_streq(const char *a, const char *b);

#endif
