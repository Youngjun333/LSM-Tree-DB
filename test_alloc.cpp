/**
 * test_alloc.c — Unit tests for arena and slab allocators.
 *
 * Build: make test (or compile manually with -llsmengine -lpthread)
 */
#include "arena.h"
#include "slab.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <pthread.h>

#define TEST(name) static void name(void)
#define RUN(name)  do { printf("  %-40s", #name); name(); printf("PASS\n"); } while(0)

/* ─── Arena Tests ──────────────────────────────────────────── */

TEST(test_arena_basic_alloc) {
    arena_t arena;
    assert(arena.is_initialized());

    void *p1 = arena_alloc_default(&arena, 100);
    assert(p1 != nullptr);

    void *p2 = arena_alloc_default(&arena, 200);
    assert(p2 != nullptr);
    assert(p2 != p1);

    /* Verify no overlap */
    assert((uint8_t *)p2 >= (uint8_t *)p1 + 100);

    assert(arena.bytes_used() >= 300);
}

TEST(test_arena_alignment) {
    arena_t arena;
    assert(arena.is_initialized());

    void *p1 = arena.alloc(7, 64);  /* 64-byte aligned */
    assert(p1 != nullptr);
    assert(((uintptr_t)p1 & 63) == 0);  /* check alignment */

    void *p2 = arena.alloc(1, 4096);  /* page aligned */
    assert(p2 != nullptr);
    assert(((uintptr_t)p2 & 4095) == 0);

}

TEST(test_arena_large_alloc) {
    arena_t arena(4096);  /* small blocks */
    assert(arena.is_initialized());

    /* Alloc larger than block size — should trigger new block */
    void *p = arena_alloc_default(&arena, 8192);
    assert(p != nullptr);

}

typedef struct {
    arena_t *arena;
    int      allocs;
} thread_arg_t;

static void *arena_thread_fn(void *arg) {
    thread_arg_t *ta = (thread_arg_t *)arg;
    for (int i = 0; i < ta->allocs; i++) {
        void *p = ta->arena->alloc(64);
        assert(p != nullptr);
        memset(p, 0xAB, 64);  /* write pattern to detect corruption */
    }
    return nullptr;
}

TEST(test_arena_concurrent) {
    arena_t arena;
    assert(arena.is_initialized());

    #define N_THREADS 8
    #define ALLOCS_PER_THREAD 10000

    pthread_t threads[N_THREADS];
    thread_arg_t args[N_THREADS];

    for (int i = 0; i < N_THREADS; i++) {
        args[i] = thread_arg_t{ .arena = &arena, .allocs = ALLOCS_PER_THREAD };
        pthread_create(&threads[i], nullptr, arena_thread_fn, &args[i]);
    }
    for (int i = 0; i < N_THREADS; i++) {
        pthread_join(threads[i], nullptr);
    }

    assert(arena.bytes_used() >= N_THREADS * ALLOCS_PER_THREAD * 64);
}

/* ─── Slab Tests ───────────────────────────────────────────── */

TEST(test_slab_basic) {
    slab_t slab(64, 100);
    assert(slab.is_initialized());

    void *p1 = slab.alloc();
    assert(p1 != nullptr);

    void *p2 = slab.alloc();
    assert(p2 != nullptr);
    assert(p2 != p1);

    /* Free and re-alloc should reuse */
    slab.free(p1);
    void *p3 = slab.alloc();
    assert(p3 == p1);  /* should get the same slot back */

    slab.free(p2);
    slab.free(p3);
}

TEST(test_slab_exhaust_and_grow) {
    slab_t slab(32, 4);  /* only 4 objects per page */
    assert(slab.is_initialized());

    void *ptrs[20];
    for (int i = 0; i < 20; i++) {
        ptrs[i] = slab.alloc();
        assert(ptrs[i] != nullptr);
    }

    for (int i = 0; i < 20; i++) {
        slab.free(ptrs[i]);
    }

}

/* ─── Main ─────────────────────────────────────────────────── */

int main(void)
{
    printf("=== Allocator Tests ===\n");
    RUN(test_arena_basic_alloc);
    RUN(test_arena_alignment);
    RUN(test_arena_large_alloc);
    RUN(test_arena_concurrent);
    RUN(test_slab_basic);
    RUN(test_slab_exhaust_and_grow);
    printf("All allocator tests passed!\n\n");
    return 0;
}
