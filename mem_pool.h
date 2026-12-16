#ifndef MEM_POOL_H
#define MEM_POOL_H
#include <stdint.h>

typedef struct {
  uint8_t mem_pool[1024];
  uint32_t free_map;
} mem_pool_t;

int pool_init(mem_pool_t *pool);

void *mem_alloc(mem_pool_t *pool);

void mem_free(mem_pool_t *pool, void *ptr);

#endif
