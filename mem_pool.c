#include "mem_pool.h"

int pool_init(mem_pool_t *pool) {
  pool->free_map = 0; // all chuncks free during init
  return 1;
}

void *mem_alloc(mem_pool_t *pool) {
  for (int i = 0; i < 32; i++) {
    if ((pool->free_map & (1U << i)) == 0) {
      pool->free_map |= (1U << i);
      return &pool->mem_pool[i * 32];
    }
  }
  return NULL;
}

void mem_free(mem_pool_t *pool, void *ptr) {
  // how to find which chunk it is and mark it free in free_map might me wrong
  // im guessing
  for (int i = 0; i < 32; i++) {
    if (&pool->mem_pool[i * 32] == ptr) {
      pool->free_map &= ~(1U << i);
      return;
    }
  }
  return;
}
