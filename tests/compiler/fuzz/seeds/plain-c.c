/* deterministic fuzz case seed=0x5EED1234 */
#include <stdio.h>
enum E { E0=0, E1=1, E2=2 };
struct P { int x; int y; double d; };
union U { int i; char c[4]; };
typedef int (*binop_t)(int,int);
static int h_add(int a,int b){ return a+b; }
static int h_mul(int a,int b){ return a*b; }
static int h_sum3(int *p){ return p[0]+p[1]+p[2]+p[3]; }
static int fib(int n){ if(n<2) return n; return fib(n-1)+fib(n-2); }
int g_arr[4] = {1,2,3,4};
struct P gs = {1,2,3.0};
union U gu = {0};
int main(void){
  int vi=4, vj=2, vii=6, vjj=3, vk=1;
  unsigned vu=5; short vs=3; char vc=2; unsigned char vuc=7;
  double vd=2.5; int *pi=g_arr; char *pc=(char*)g_arr;
  struct P ls = {4,5,6.0}; union U lu = {7};
  binop_t fp = h_add;
  { printf("P %d\n", *pi); }
  { printf("E %d\n", (int)((sizeof(int) ^ 3))); }
  { printf("E %d\n", (int)(((6 & 5) | 4))); }
  { printf("T %d\n", (int)(double)7 / 2); }
  { printf("T %d\n", (int)(signed char)200); }
  { printf("H %d\n", h_mul(5, 3)); }
  { int ia[3] = {4, 4, 0}; printf("I %d\n", ia[0]+ia[1]+ia[2]); }
  { char cs[4] = "abc"; printf("I %d\n", (int)cs[1]); }
  { printf("E %d\n", (int)(((vuc << 1) | 3))); }
  { if((((E1 ^ 5) - 0) == (vk ^ 1))) printf("K %d\n", 1); else printf("K %d\n", 0); }
  { struct P sp = {4, 6}; printf("I %d\n", sp.x+sp.y); }
  { printf("P %d\n", *(pc + 8)); }
  { printf("E %d\n", (int)((12 % 3))); }
  { printf("H %d\n", fp(8, 9)); }
  { printf("E %d\n", (int)(3)); }
  { printf("E %d\n", (int)(((vj ^ 5) | 6))); }
  { printf("F %.3f\n", (double)sizeof(int)); }
  { printf("F %.3f\n", 0.5); }
  { printf("P %d\n", *(pc + 0)); }
  { for(int i0=0;i0<3;i0++){ for(int j0=0;j0<2;j0++){ printf("K %d\n", i0*10+j0); if(j0==1) break; } } }
  { pc = (char *)&g_arr[0]; printf("P %d\n", (int)*pc); }
  { ls.x = 6; ls.y = 12; printf("S %d\n", ls.x - ls.y); }
  { printf("C %d\n", (((vi ^ 1) | 2) > h_sum3(g_arr))); }
  return 0;
}
