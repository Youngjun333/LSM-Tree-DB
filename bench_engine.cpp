/**
 * bench_engine.c — Benchmarks for the LSM engine.
 *
 * Measures throughput for sequential/random writes and reads.
 */
#include "engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include <vector>

static double now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static void bench_sequential_writes(lsm_engine_t *engine, int count) {
    char key[32], val[128];
    double start = now_sec();

    for (int i = 0; i < count; i++) {
        snprintf(key, sizeof(key), "key_%012d", i);
        snprintf(val, sizeof(val), "value_%012d_padding_to_fill", i);
        lsm_slice_t k = { .data = (uint8_t *)key, .len = strlen(key) };
        lsm_slice_t v = { .data = (uint8_t *)val, .len = strlen(val) };
        engine->put(&k, &v);
    }

    double elapsed = now_sec() - start;
    printf("  Sequential writes: %d ops in %.3f sec = %.0f ops/sec\n",
           count, elapsed, count / elapsed);
}

static void bench_random_reads(lsm_engine_t *engine, int count, int key_space) {
    char key[32];
    int found = 0, notfound = 0;
    double start = now_sec();

    for (int i = 0; i < count; i++) {
        int k = rand() % key_space;
        snprintf(key, sizeof(key), "key_%012d", k);
        lsm_slice_t ks = { .data = (uint8_t *)key, .len = strlen(key) };
        uint8_t *val;
        size_t vlen;
        if (engine->get(&ks, &val, &vlen) == LSM_OK) {
            found++;
            free(val);
        } else {
            notfound++;
        }
    }

    double elapsed = now_sec() - start;
    printf("  Random reads: %d ops in %.3f sec = %.0f ops/sec (found=%d miss=%d)\n",
           count, elapsed, count / elapsed, found, notfound);
}

typedef struct {
    lsm_engine_t *engine;
    int            start;
    int            count;
} writer_arg_t;

static void *writer_thread(void *arg) {
    writer_arg_t *a = (writer_arg_t *)arg;
    char key[32], val[128];
    for (int i = 0; i < a->count; i++) {
        snprintf(key, sizeof(key), "mkey_%012d", a->start + i);
        snprintf(val, sizeof(val), "mval_%012d_fill", a->start + i);
        lsm_slice_t k = { .data = (uint8_t *)key, .len = strlen(key) };
        lsm_slice_t v = { .data = (uint8_t *)val, .len = strlen(val) };
        a->engine->put(&k, &v);
    }
    return nullptr;
}

static void bench_concurrent_writes(lsm_engine_t *engine, int threads, int per_thread) {
    std::vector<pthread_t> tids(static_cast<size_t>(threads));
    std::vector<writer_arg_t> args(static_cast<size_t>(threads));
    double start = now_sec();

    for (int i = 0; i < threads; i++) {
        args[i] = writer_arg_t{ engine, i * per_thread, per_thread };
        pthread_create(&tids[i], nullptr, writer_thread, &args[i]);
    }
    for (int i = 0; i < threads; i++) {
        pthread_join(tids[i], nullptr);
    }

    double elapsed = now_sec() - start;
    int total = threads * per_thread;
    printf("  Concurrent writes (%d threads): %d ops in %.3f sec = %.0f ops/sec\n",
           threads, total, elapsed, total / elapsed);
}

int main(void)
{
    printf("=== LSM Engine Benchmarks ===\n");

    lsm_options_t opts = lsm_default_options();
    snprintf(opts.db_path, sizeof(opts.db_path), "/tmp/lsm_bench_%d", getpid());

    lsm_engine_t engine(opts);
    if (!engine.is_open()) {
        fprintf(stderr, "Failed to open engine\n");
        return 1;
    }

    bench_sequential_writes(&engine, 1000000);
    bench_random_reads(&engine, 500000, 1000000);
    bench_concurrent_writes(&engine, 8, 125000);

    /* Cleanup */
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "rm -rf %s", opts.db_path);
    system(cmd);

    printf("Done.\n");
    return 0;
}
