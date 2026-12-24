/* Minimal safelibs shim for the browser WASM playground.
 * Provides the subset of safe CRT APIs used by examples/safelibs.
 * Browser-runtime convenience shim (not full host safelibs). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdint.h>
#include <errno.h>

#ifndef RSIZE_MAX_MEM
#define RSIZE_MAX_MEM ((size_t)(SIZE_MAX >> 1))
#endif

typedef size_t rsize_t;
typedef int errno_t;

typedef struct { void *ptr; size_t size; size_t elem_size; } rec_t;
static rec_t g_recs[1024];
static size_t g_nrecs = 0;

static void rec_add(void *p, size_t sz, size_t es){ if(!p) return; if(g_nrecs < 1024){ g_recs[g_nrecs].ptr=p; g_recs[g_nrecs].size=sz; g_recs[g_nrecs].elem_size=es ? es : 1u; g_nrecs++; } }
static size_t rec_size(const void *p){ for(size_t i=0;i<g_nrecs;i++){ if(g_recs[i].ptr==p) return g_recs[i].size; } return 0; }
static size_t rec_elem(const void *p){ for(size_t i=0;i<g_nrecs;i++){ if(g_recs[i].ptr==p) return g_recs[i].elem_size; } return 0; }
static void rec_del(const void *p){ for(size_t i=0;i<g_nrecs;i++){ if(g_recs[i].ptr==p){ g_recs[i]=g_recs[g_nrecs-1]; g_nrecs--; return; } } }

void *malloc_s(size_t size){
    if(size == 0) size = 1;
    if(size > RSIZE_MAX_MEM){ errno = EINVAL; return NULL; }
    void *p = malloc(size);
    if(p) rec_add(p,size,1); else errno = ENOMEM;
    return p;
}
void *calloc_s(size_t count, size_t size){
    if(count == 0 || size == 0){ count=1; size=1; }
    if(size != 0 && count > RSIZE_MAX_MEM/size){ errno = EOVERFLOW; return NULL; }
    size_t total = count*size;
    void *p = calloc(1,total);
    if(p) rec_add(p,total,size); else errno = ENOMEM;
    return p;
}
void *realloc_s(void *ptr, size_t size){
    if(ptr == NULL) return malloc_s(size);
    if(size == 0){ rec_del(ptr); free(ptr); return NULL; }
    if(size > RSIZE_MAX_MEM){ errno = EINVAL; return NULL; }
    size_t es = rec_elem(ptr);
    void *p = realloc(ptr,size);
    if(p){ rec_del(ptr); rec_add(p,size,es); } else errno = ENOMEM;
    return p;
}
void free_s(void *ptr){ if(!ptr) return; rec_del(ptr); free(ptr); }

size_t cplus_safe_ptr_size(const void *ptr){ return rec_size(ptr); }
size_t cplus_safe_ptr_elem_size(const void *ptr){ return rec_elem(ptr); }
size_t cplus_safe_ptr_count(const void *ptr){ size_t es = rec_elem(ptr); return es ? rec_size(ptr) / es : 0; }

errno_t cplus_memcpy_s(void *dest, rsize_t dmax, const void *src, rsize_t smax){
    if(!dest || !src) return EINVAL;
    if(dmax > RSIZE_MAX_MEM || smax > RSIZE_MAX_MEM) return EINVAL;
    if(smax > dmax){ memset(dest,0,dmax < (rsize_t)1024*1024 ? dmax : 0); return ERANGE; }
    memmove(dest,src,smax);
    return 0;
}
errno_t cplus_memset_s(void *dest, rsize_t dmax, int value, rsize_t n){
    if(!dest) return EINVAL;
    if(dmax > RSIZE_MAX_MEM) return EINVAL;
    if(n > dmax){ memset(dest,0,dmax < (rsize_t)1024*1024 ? dmax : 0); return ERANGE; }
    memset(dest,value,n);
    return 0;
}
errno_t cplus_memmove_s(void *dest, rsize_t dmax, const void *src, rsize_t smax){
    if(!dest || !src) return EINVAL;
    if(dmax > RSIZE_MAX_MEM || smax > RSIZE_MAX_MEM) return EINVAL;
    if(smax > dmax){ memset(dest,0,dmax < (rsize_t)1024*1024 ? dmax : 0); return ERANGE; }
    memmove(dest,src,smax);
    return 0;
}

errno_t cplus_strcpy_s(char *dest, rsize_t dmax, const char *src){
    if(!dest || !src) return EINVAL;
    size_t n = strlen(src);
    if(n + 1 > dmax){ if(dmax) dest[0]='\0'; return ERANGE; }
    memcpy(dest,src,n+1); return 0;
}
errno_t cplus_strcat_s(char *dest, rsize_t dmax, const char *src){
    if(!dest || !src) return EINVAL;
    size_t dl = strnlen(dest, dmax); if(dl==dmax){ if(dmax) dest[0]='\0'; return EINVAL; }
    size_t sl = strlen(src);
    if(dl + sl + 1 > dmax){ if(dmax) dest[0]='\0'; return ERANGE; }
    memcpy(dest+dl, src, sl+1); return 0;
}
rsize_t cplus_strnlen_s(const char *str, rsize_t smax){
    if(!str) return 0;
    size_t n=0; while(n<smax && str[n]) n++; return n;
}

static int vsnprintf_checked(char *dest, size_t dmax, const char *fmt, va_list ap){
    if(!dest || !fmt || dmax==0) return -1;
    int n = vsnprintf(dest, dmax, fmt, ap);
    if(n < 0 || (size_t)n >= dmax){ dest[dmax-1]='\0'; return -1; }
    return n;
}

int cplus_snprintf_s_checked(int fmt_is_literal, size_t known_dmax, char *dest, size_t dmax, const char *fmt, ...){
    (void)fmt_is_literal; (void)known_dmax;
    va_list ap; va_start(ap, fmt);
    int n = vsnprintf_checked(dest, dmax, fmt, ap);
    va_end(ap);
    return n;
}
int cplus_sprintf_s_checked(int fmt_is_literal, size_t known_dmax, char *dest, size_t dmax, const char *fmt, ...){
    (void)fmt_is_literal; (void)known_dmax;
    va_list ap; va_start(ap, fmt);
    int n = vsnprintf_checked(dest, dmax, fmt, ap);
    va_end(ap);
    return n;
}
int cplus_printf_s_checked(int fmt_is_literal, const char *fmt, ...){
    (void)fmt_is_literal;
    if(!fmt) return -1;
    va_list ap; va_start(ap, fmt);
    int n = vprintf(fmt, ap);
    va_end(ap);
    return n;
}

FILE *cplus_fopen_s(const char *name, const char *mode){ if(!name||!mode) return NULL; return fopen(name,mode); }
int cplus_fclose_s(FILE *stream){ if(!stream) return EOF; return fclose(stream); }
char *cplus_fgets_s_checked(char *buf, size_t known_bmax, int n, FILE *stream){
    (void)known_bmax; if(!buf||!stream||n<=0) return NULL; return fgets(buf,n,stream);
}
size_t cplus_fwrite_s_checked(const void *buf, size_t known_bmax, size_t bmax, size_t size, size_t count, FILE *stream){
    (void)known_bmax; (void)bmax; if(!buf||!stream) return 0; return fwrite(buf,size,count,stream);
}
size_t cplus_fread_s_checked(void *buf, size_t known_bmax, size_t bmax, size_t size, size_t count, FILE *stream){
    (void)known_bmax; (void)bmax; if(!buf||!stream) return 0; return fread(buf,size,count,stream);
}
int cplus_getenv_s(size_t *len, char *value, size_t valuesz, const char *name){
    (void)len; (void)value; (void)valuesz; (void)name; return ENOENT;
}

/* auto wrappers minimal */
void *cplus_memcpy_s_auto(void *dest, const void *src, size_t n, size_t known_dmax){
    (void)known_dmax; if(!dest||!src) return NULL; return memmove(dest,src,n);
}
void *cplus_memmove_s_auto(void *dest, const void *src, size_t n, size_t known_dmax){
    (void)known_dmax; if(!dest||!src) return NULL; return memmove(dest,src,n);
}
void *cplus_memset_s_auto(void *dest, int value, size_t n, size_t known_dmax){
    (void)known_dmax; if(!dest) return NULL; return memset(dest,value,n);
}
int cplus_memcmp_s_auto(const void *s1, const void *s2, size_t n, size_t known_s1, size_t known_s2){
    (void)known_s1; (void)known_s2; if(!s1||!s2) return -1; return memcmp(s1,s2,n);
}
char *cplus_strcpy_s_auto(char *dest, const char *src, size_t known_dmax){
    if(!dest||!src) return NULL; size_t n=strlen(src); if(known_dmax!=(size_t)-1 && n+1>known_dmax){ if(known_dmax)dest[0]=0; return NULL; }
    memcpy(dest,src,n+1); return dest;
}
char *cplus_strncpy_s_auto(char *dest, const char *src, size_t n, size_t known_dmax){
    (void)known_dmax; if(!dest||!src) return NULL; strncpy(dest,src,n); if(known_dmax>0 && n<known_dmax) dest[n<n? n:known_dmax-1]='\0'; return dest;
}
char *cplus_strcat_s_auto(char *dest, const char *src, size_t known_dmax){ (void)known_dmax; if(!dest||!src) return NULL; return strcat(dest,src); }
char *cplus_strncat_s_auto(char *dest, const char *src, size_t n, size_t known_dmax){ (void)known_dmax; if(!dest||!src) return NULL; strncat(dest,src,n); return dest; }
