#include "mem_pool.h"
#include <stdint.h>
#include <stdio.h>

static int passed = 0;
static int failed = 0;

static void check(int cond, const char *msg) {
  if (cond) {
    printf("[PASS] %s\n", msg);
    passed++;
  } else {
    printf("[FAIL] %s\n", msg);
    failed++;
  }
}

static void fill(uint8_t *p, size_t n, uint8_t val) {
  for (size_t i = 0; i < n; i++) {
    p[i] = val;
  }
}

static int verify(const uint8_t *p, size_t n, uint8_t val) {
  for (size_t i = 0; i < n; i++) {
    if (p[i] != val) {
      return 0;
    }
  }
  return 1;
}

static int in_bounds(const mem_pool_t *pool, const void *ptr, size_t size) {
  const uint8_t *start = pool->mem_pool + sizeof(block_header_t);
  const uint8_t *end = pool->mem_pool + CAPACITY;
  const uint8_t *p = (const uint8_t *)ptr;
  return p >= start && p <= end && size <= (size_t)(end - p);
}

int main(void) {
  mem_pool_t heap;

  printf("CAPACITY=%d, header=%zu, align=%zu\n\n", CAPACITY,
         sizeof(block_header_t), (size_t)ALIGNMENT);

  /* 1. Init */
  printf("--- Init ---\n");
  check(pool_init(&heap) == 1, "pool_init returns 1");
  block_header_t *head = (block_header_t *)heap.head;
  check(head->is_free && head->next == NULL &&
            head->allocated_size == CAPACITY - sizeof(block_header_t),
        "initial block spans usable pool");

  /* 2. Basic alloc, read/write, alignment, free, double free */
  printf("\n--- Basic alloc & free ---\n");
  int *arr = mem_alloc(&heap, 32 * sizeof(int));
  printf("arr = %p (mod %zu = %zu)\n", (void *)arr, (size_t)ALIGNMENT,
         (size_t)((uintptr_t)arr % ALIGNMENT));
  check(arr != NULL && in_bounds(&heap, arr, 32 * sizeof(int)),
        "alloc 32 ints in bounds");
  check(((uintptr_t)arr % ALIGNMENT) == 0, "returned pointer is aligned");

  for (int i = 0; i < 32; i++) {
    arr[i] = i * 2;
  }
  int data_ok = 1;
  for (int i = 0; i < 32; i++) {
    if (arr[i] != i * 2) {
      data_ok = 0;
    }
  }
  check(data_ok, "written ints read back intact");
  check(mem_free(&heap, arr) == 1, "valid free returns 1");
  check(mem_free(&heap, arr) == 0, "double free returns 0");

  /* 3. Multiple blocks, isolation, reuse, invalid frees */
  printf("\n--- Multiple allocs, reuse & invalid frees ---\n");
  pool_init(&heap);
  uint8_t *p1 = mem_alloc(&heap, 10);
  uint8_t *p2 = mem_alloc(&heap, 64);
  uint8_t *p3 = mem_alloc(&heap, 20);
  printf("p1=%p (mod %zu=%zu), p2=%p (mod %zu=%zu), p3=%p (mod %zu=%zu)\n",
         (void *)p1, (size_t)ALIGNMENT, (size_t)((uintptr_t)p1 % ALIGNMENT),
         (void *)p2, (size_t)ALIGNMENT, (size_t)((uintptr_t)p2 % ALIGNMENT),
         (void *)p3, (size_t)ALIGNMENT, (size_t)((uintptr_t)p3 % ALIGNMENT));

  check(p1 && p2 && p3, "three allocations succeed");
  check(((uintptr_t)p1 % ALIGNMENT) == 0 && ((uintptr_t)p2 % ALIGNMENT) == 0 &&
            ((uintptr_t)p3 % ALIGNMENT) == 0,
        "all three pointers are aligned");
  fill(p1, 10, 0x11);
  fill(p2, 64, 0x22);
  fill(p3, 20, 0x33);
  check(verify(p1, 10, 0x11) && verify(p2, 64, 0x22) && verify(p3, 20, 0x33),
        "blocks do not overwrite each other");

  check(mem_free(&heap, p2) == 1, "free middle block p2");
  check(verify(p1, 10, 0x11) && verify(p3, 20, 0x33),
        "neighbors intact after freeing p2");

  uint8_t *p2_re = mem_alloc(&heap, 64);
  printf("reallocated p2_re=%p (old p2=%p)\n", (void *)p2_re, (void *)p2);
  check(p2_re == p2, "reallocating same size reuses freed block p2");

  int stack_var = 0;
  check(mem_free(&heap, NULL) == 0, "free(NULL) returns 0");
  check(mem_free(&heap, &stack_var) == 0, "free(stack pointer) returns 0");
  check(mem_free(&heap, p1 + 1) == 0, "free(interior pointer) returns 0");

  /* 4. Coalescing */
  printf("\n--- Coalescing ---\n");
  size_t sz = 128;
  size_t usable = CAPACITY - sizeof(block_header_t);
  size_t rem_after_ab = usable - 2 * (sz + sizeof(block_header_t));
  /* Stopper leaves tail smaller than 2*sz so allocation proves A+B merged */
  size_t stopper_sz = ((rem_after_ab - sz) / ALIGNMENT) * ALIGNMENT;

  pool_init(&heap);
  void *a = mem_alloc(&heap, sz);
  void *b = mem_alloc(&heap, sz);
  void *c = mem_alloc(&heap, stopper_sz);
  (void)c;
  mem_free(&heap, b);
  mem_free(&heap, a);
  void *m1 = mem_alloc(&heap, 2 * sz);
  printf("free B then A -> alloc %zu returned %p (A=%p)\n", 2 * sz, m1, a);
  check(m1 == a, "forward coalesce (free B, then A)");

  pool_init(&heap);
  a = mem_alloc(&heap, sz);
  b = mem_alloc(&heap, sz);
  c = mem_alloc(&heap, stopper_sz);
  (void)c;
  mem_free(&heap, a);
  mem_free(&heap, b);
  void *m2 = mem_alloc(&heap, 2 * sz);
  printf("free A then B -> alloc %zu returned %p (A=%p)\n", 2 * sz, m2, a);
  check(m2 == a, "backward coalesce (free A, then B)");

  /* 5. Edge cases */
  printf("\n--- Edge cases ---\n");
  pool_init(&heap);
  check(mem_alloc(&heap, CAPACITY) == NULL, "alloc full CAPACITY returns NULL");
  check(mem_alloc(&heap, 0) == NULL, "alloc(0) returns NULL");

  pool_init(&heap);
  check(mem_alloc(&heap, SIZE_MAX) == NULL, "alloc(SIZE_MAX) returns NULL");

  printf("\nSummary: %d passed, %d failed\n", passed, failed);
  return failed == 0 ? 0 : 1;
}
