#include "mem_pool.h"
#include <stddef.h>
#include <stdio.h>

void coalesce(block_header_t *block_1, block_header_t *block_2);

int pool_init(mem_pool_t *pool) {
  block_header_t *block = (block_header_t *)pool;

  block->allocated_size = CAPACITY - sizeof(block_header_t);
  block->is_free = true;
  block->next = NULL;

  pool->head = block;

  return 1;
}

void *mem_alloc(mem_pool_t *pool, size_t size) {
  block_header_t *check_block = (block_header_t *)pool;
  size = (size + (ALIGNMENT - 1)) & ~(ALIGNMENT - 1);
  if (size == 0)
    return NULL;
  while (check_block != NULL) {
    if (check_block->is_free && check_block->allocated_size >= size) {
      if (check_block->allocated_size == size) {
        check_block->is_free = false;
        return (void *)(check_block + 1);
      } else if (check_block->allocated_size >=
                 (size + sizeof(block_header_t))) {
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
        if (check_block->next != NULL && check_block->next->is_free == true) {
          coalesce(check_block, check_block->next);
        }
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

void coalesce(block_header_t *block_1, block_header_t *block_2) {
  if (block_2->next != NULL) {
    block_1->next = block_2->next;
  } else {
    block_1->next = NULL;
  }

  block_1->allocated_size = block_1->allocated_size + block_2->allocated_size +
                            sizeof(block_header_t);

  return;
}
