#include "mem_pool.h"
#include <stdio.h>

int main() {

  mem_pool_t heap;

  pool_init(&heap);

  printf("pool start address : %p\n", (void *)&heap);

  int *mem_addr = mem_alloc(&heap, 32 * sizeof(int));
  printf("allocated block address : %p\n", (void *)mem_addr);

  for (int i = 0; i < 32; i++) {
    mem_addr[i] = i * 2;
  }

  for (int i = 0; i < 32; i++) {
    printf("%d\n", mem_addr[i]);
  }
  printf("going to free here\r\n");
  mem_free(&heap, mem_addr);
  mem_free(&heap, mem_addr);
  int *mem_addr2 = mem_alloc(&heap, 64);
  printf("second block address %p", (void *)mem_addr2);
  // for (int i = 0; i < 32; i++) {
  //   printf("%d\n", mem_addr[i]);
  // }

  return 0;
}
