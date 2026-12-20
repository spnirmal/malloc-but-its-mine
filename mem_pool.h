#ifndef MEM_POOL_H
#define MEM_POOL_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define CAPACITY 1024
#define ALIGNMENT _Alignof(max_align_t)

typedef struct {
  uint8_t mem_pool[CAPACITY];
  void *head;
} mem_pool_t;

typedef struct block_header_t {
  size_t allocated_size;
  bool is_free;
  struct block_header_t *next;
} block_header_t;

int pool_init(mem_pool_t *pool);

void *mem_alloc(mem_pool_t *pool, size_t size);

int mem_free(mem_pool_t *pool, void *ptr);

#endif
