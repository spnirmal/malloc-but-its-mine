#include "mem_pool.h"
#include <stddef.h>
#include <stdio.h>

int pool_init(mem_pool_t *pool) {
  block_header_t *block = (block_header_t *)pool;

  block->allocated_size = CAPACITY;
  block->is_free = true;
  block->next = NULL;

  pool->head = block;

  return 1;
}

void *mem_alloc(mem_pool_t *pool, size_t size) {
  block_header_t *check_block = (block_header_t *)pool;

  while (check_block != NULL) {
    if (check_block->is_free &&
        check_block->allocated_size >= (size + sizeof(block_header_t))) {
      if (check_block->allocated_size == size) {
        check_block->is_free = false;
        return (void *)(check_block + 1);
      } else {
        block_header_t *remainder_block =
            (block_header_t *)((uint8_t *)(check_block + 1) + size);
        remainder_block->is_free = true;
        remainder_block->allocated_size =
            check_block->allocated_size - size - sizeof(block_header_t);
        remainder_block->next =
            check_block->next != NULL ? check_block->next : NULL;

        check_block->is_free = false;
        check_block->allocated_size = size;
        check_block->next = remainder_block;

        return (void *)(check_block + 1);
      }
    } else {
      check_block = check_block->next;
    }
  }
  return NULL;
}

int mem_free(mem_pool_t *pool, void *ptr) {
  block_header_t *check_block = (block_header_t *)pool->head;
  while (check_block != NULL) {
    if (ptr == (check_block + 1)) {
      if (!check_block->is_free) {
        check_block->is_free = true;
        ptr = NULL;
        printf("successfull free\n");
        return 1;
      } else {
        // check_block = check_block->next;
        printf("double free\n");
        return 0;
      }
    } else {
      check_block = check_block->next;
    }
  }
  return 0;
}
