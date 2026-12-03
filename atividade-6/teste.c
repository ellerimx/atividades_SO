#include <stdio.h>
#include <stdint.h>
#include "memory.h"
int main(){
  mem_init();
  void *a=mem_alloc(260),*b=mem_alloc(20),*c=mem_alloc(30),*d=mem_alloc(1);
  mem_report();
  printf("free b=%d\n",mem_free(b));
  printf("free b again=%d\n",mem_free(b));
  printf("free c=%d\n",mem_free(c));
  mem_report();
  printf("free a=%d free d=%d bad=%d null=%d\n",mem_free(a),mem_free(d),mem_free((char*)a+1),mem_free(NULL));
  mem_report();
  printf("avail=%d\n",mem_avail());
  void *big=mem_alloc(64*1024*1024 + 1); printf("big=%p\n",big);
  void *x=mem_alloc(100); printf("x=%p multiplo de 16? %d\n", x, ((uintptr_t)x % 16) == 0);
  return 0;
}
