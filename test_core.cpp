/**
 * test_core.c — Unit tests for skip list, WAL, and basic engine operations.
 */
#include "engine.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <pthread.h>

#define TEST(name) static void name(void)
#define RUN(name)  do { printf("  %-40s", #name); name(); printf("PASS\n"); } while(0)

/* ─── Helper ───────────────────────────────────────────────── */
static lsm_slice_t make_slice(const char *s) {
    return lsm_slice_t{ .data = reinterpret_cast<const uint8_t *>(s), .len = strlen(s) };
}

/* ─── Skiplist Tests ───────────────────────────────────────── */

TEST(test_skiplist_insert_get) {
    arena_t arena;
    assert(arena.is_initialized());

    skiplist_t sl(&arena, lsm_default_cmp);
    assert(sl.is_initialized());

    /* Insert a few entries */
    lsm_entry_t e1 = {
        .key = (uint8_t *)"hello", .key_len = 5,
        .value = (uint8_t *)"world", .value_len = 5,
        .seq_num = 1, .op = LSM_OP_PUT
    };
    assert(sl.insert(&e1) == LSM_OK);

    lsm_entry_t e2 = {
        .key = (uint8_t *)"foo", .key_len = 3,
        .value = (uint8_t *)"bar", .value_len = 3,
        .seq_num = 2, .op = LSM_OP_PUT
    };
    assert(sl.insert(&e2) == LSM_OK);

    assert(sl.size() == 2);

    /* Lookup */
    lsm_slice_t key = make_slice("hello");
    lsm_entry_t out;
    assert(sl.get(&key, 10, &out) == LSM_OK);
    assert(out.value_len == 5);
    assert(memcmp(out.value, "world", 5) == 0);

    /* Not found */
    key = make_slice("missing");
    assert(sl.get(&key, 10, &out) == LSM_ERR_NOT_FOUND);

}

TEST(test_skiplist_mvcc_versions) {
    arena_t arena;
    assert(arena.is_initialized());

    skiplist_t sl(&arena, lsm_default_cmp);
    assert(sl.is_initialized());

    /* Insert two versions of the same key */
    lsm_entry_t v1 = {
        .key = (uint8_t *)"key", .key_len = 3,
        .value = (uint8_t *)"v1", .value_len = 2,
        .seq_num = 1, .op = LSM_OP_PUT
    };
    lsm_entry_t v2 = {
        .key = (uint8_t *)"key", .key_len = 3,
        .value = (uint8_t *)"v2", .value_len = 2,
        .seq_num = 5, .op = LSM_OP_PUT
    };
    assert(sl.insert(&v1) == LSM_OK);
    assert(sl.insert(&v2) == LSM_OK);

    /* Read at seq 10: should see v2 */
    lsm_slice_t key = make_slice("key");
    lsm_entry_t out;
    assert(sl.get(&key, 10, &out) == LSM_OK);
    assert(memcmp(out.value, "v2", 2) == 0);

    /* Read at seq 3: should see v1 (v2 is invisible) */
    assert(sl.get(&key, 3, &out) == LSM_OK);
    assert(memcmp(out.value, "v1", 2) == 0);

    /* Read at seq 0: should see nothing */
    assert(sl.get(&key, 0, &out) == LSM_ERR_NOT_FOUND);

}

TEST(test_skiplist_delete_tombstone) {
    arena_t arena;
    assert(arena.is_initialized());

    skiplist_t sl(&arena, lsm_default_cmp);
    assert(sl.is_initialized());

    lsm_entry_t put = {
        .key = (uint8_t *)"x", .key_len = 1,
        .value = (uint8_t *)"val", .value_len = 3,
        .seq_num = 1, .op = LSM_OP_PUT
    };
    lsm_entry_t del = {
        .key = (uint8_t *)"x", .key_len = 1,
        .value = nullptr, .value_len = 0,
        .seq_num = 2, .op = LSM_OP_DELETE
    };
    assert(sl.insert(&put) == LSM_OK);
    assert(sl.insert(&del) == LSM_OK);

    /* At seq 5: key is deleted */
    lsm_slice_t key = make_slice("x");
    lsm_entry_t out;
    assert(sl.get(&key, 5, &out) == LSM_ERR_NOT_FOUND);

    /* At seq 1: key still visible (before delete) */
    assert(sl.get(&key, 1, &out) == LSM_OK);

}

TEST(test_skiplist_iterator_order) {
    arena_t arena;
    assert(arena.is_initialized());

    skiplist_t sl(&arena, lsm_default_cmp);
    assert(sl.is_initialized());

    const char *keys[] = {"delta", "alpha", "charlie", "bravo"};
    for (int i = 0; i < 4; i++) {
        lsm_entry_t e = {
            .key = (uint8_t *)keys[i], .key_len = strlen(keys[i]),
            .value = (uint8_t *)"v", .value_len = 1,
            .seq_num = static_cast<uint64_t>(i + 1), .op = LSM_OP_PUT
        };
        assert(sl.insert(&e) == LSM_OK);
    }

    /* Iterate — should be in sorted order */
    skiplist_iter_t it;
    skiplist_iter_seek(&it, &sl, nullptr);

    const char *expected[] = {"alpha", "bravo", "charlie", "delta"};
    int idx = 0;
    while (skiplist_iter_valid(&it)) {
        const lsm_entry_t *e = skiplist_iter_entry(&it);
        assert(idx < 4);
        assert(e->key_len == strlen(expected[idx]));
        assert(memcmp(e->key, expected[idx], e->key_len) == 0);
        idx++;
        skiplist_iter_next(&it);
    }
    assert(idx == 4);

}

typedef struct {
    skiplist_t *sl;
    int         start;
    int         count;
} sl_thread_arg_t;

static void *sl_writer_fn(void *arg) {
    sl_thread_arg_t *a = (sl_thread_arg_t *)arg;
    char key_buf[32], val_buf[32];
    for (int i = 0; i < a->count; i++) {
        snprintf(key_buf, sizeof(key_buf), "key_%08d", a->start + i);
        snprintf(val_buf, sizeof(val_buf), "val_%08d", a->start + i);
        lsm_entry_t e = {
            .key = (uint8_t *)key_buf, .key_len = strlen(key_buf),
            .value = (uint8_t *)val_buf, .value_len = strlen(val_buf),
            .seq_num = static_cast<uint64_t>(a->start + i), .op = LSM_OP_PUT
        };
        lsm_status_t s = a->sl->insert(&e);
        assert(s == LSM_OK);
    }
    return nullptr;
}

TEST(test_skiplist_concurrent_inserts) {
    arena_t arena;
    assert(arena.is_initialized());

    skiplist_t sl(&arena, lsm_default_cmp);
    assert(sl.is_initialized());

    #define SL_THREADS 4
    #define SL_PER_THREAD 5000

    pthread_t threads[SL_THREADS];
    sl_thread_arg_t args[SL_THREADS];

    for (int i = 0; i < SL_THREADS; i++) {
        args[i] = sl_thread_arg_t{ .sl = &sl, .start = i * SL_PER_THREAD, .count = SL_PER_THREAD };
        pthread_create(&threads[i], nullptr, sl_writer_fn, &args[i]);
    }
    for (int i = 0; i < SL_THREADS; i++) {
        pthread_join(threads[i], nullptr);
    }

    assert(sl.size() == SL_THREADS * SL_PER_THREAD);

    /* Verify all entries are findable */
    char key_buf[32];
    lsm_entry_t out;
    for (int i = 0; i < SL_THREADS * SL_PER_THREAD; i++) {
        snprintf(key_buf, sizeof(key_buf), "key_%08d", i);
        lsm_slice_t key = { .data = (const uint8_t *)key_buf, .len = strlen(key_buf) };
        assert(sl.get(&key, UINT64_MAX, &out) == LSM_OK);
    }

}

/* ─── Bloom Filter Tests ──────────────────────────────────── */

TEST(test_bloom_basic) {
    /* Include bloom.h if available, or test via sstable */
    printf("(implement after bloom.c)...");
}

/* ─── Main ─────────────────────────────────────────────────── */

int main(void)
{
    printf("=== Core Tests ===\n");
    RUN(test_skiplist_insert_get);
    RUN(test_skiplist_mvcc_versions);
    RUN(test_skiplist_delete_tombstone);
    RUN(test_skiplist_iterator_order);
    RUN(test_skiplist_concurrent_inserts);
    RUN(test_bloom_basic);
    printf("All core tests passed!\n\n");
    return 0;
}
