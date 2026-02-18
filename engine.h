/**
 * engine.h — Top-level LSM-tree storage engine API.
 */
#ifndef LSM_ENGINE_H
#define LSM_ENGINE_H

#include "arena.h"
#include "common.h"
#include "compaction.h"
#include "mvcc.h"
#include "rcu.h"
#include "skiplist.h"
#include "sstable.h"
#include "uring.h"
#include "wal.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <pthread.h>

struct lsm_options_t {
    std::size_t memtable_size_mb;
    std::size_t uring_queue_depth;
    int max_levels;
    int level_ratio;
    std::size_t bloom_bits_per_key;
    bool use_direct_io;
    char db_path[256];
};

inline lsm_options_t lsm_default_options() {
    lsm_options_t opts{};
    opts.memtable_size_mb = LSM_MEMTABLE_SIZE_MB;
    opts.uring_queue_depth = LSM_URING_QUEUE_DEPTH;
    opts.max_levels = LSM_MAX_LEVELS;
    opts.level_ratio = LSM_LEVEL_RATIO;
    opts.bloom_bits_per_key = LSM_BLOOM_BITS_PER_KEY;
    opts.use_direct_io = true;
    std::snprintf(opts.db_path, sizeof(opts.db_path), "%s", "./lsmdb");
    return opts;
}

class lsm_engine_t {
public:
    lsm_engine_t() = default;
    explicit lsm_engine_t(const lsm_options_t &opts_in) { (void)open(&opts_in); }
    ~lsm_engine_t() { (void)close(); }

    lsm_engine_t(const lsm_engine_t &) = delete;
    lsm_engine_t &operator=(const lsm_engine_t &) = delete;
    lsm_engine_t(lsm_engine_t &&) = delete;
    lsm_engine_t &operator=(lsm_engine_t &&) = delete;

    std::unique_ptr<skiplist_t> active_memtable{};
    std::unique_ptr<arena_t> active_arena{};

    std::atomic<skiplist_t *> imm_memtable{nullptr};
    std::unique_ptr<arena_t> imm_arena{};

    struct level_t {
        sstable_reader_t **tables{nullptr};
        std::size_t count{0};
    } levels[LSM_MAX_LEVELS]{};

    wal_t wal{};
    lsm_uring_t uring{};
    mvcc_t mvcc{};
    rcu_t rcu{};

    pthread_t flush_thread{};
    pthread_t compaction_thread{};
    std::atomic<bool> shutdown{false};
    pthread_cond_t flush_cond{};
    pthread_mutex_t flush_mutex{};

    lsm_options_t opts{};
    pthread_rwlock_t level_lock{};
    std::atomic<std::uint64_t> next_file_id{1};

    lsm_status_t open(const lsm_options_t *opts);
    lsm_status_t close();
    lsm_status_t put(const lsm_slice_t *key, const lsm_slice_t *value);
    lsm_status_t get(const lsm_slice_t *key, std::uint8_t **value_out, std::size_t *value_len_out);
    lsm_status_t del(const lsm_slice_t *key);
    lsm_status_t txn_begin(lsm_txn_t *txn, bool read_only);
    lsm_status_t txn_put(lsm_txn_t *txn, const lsm_slice_t *key, const lsm_slice_t *value);
    lsm_status_t txn_get(lsm_txn_t *txn, const lsm_slice_t *key, std::uint8_t **value_out, std::size_t *value_len_out);
    lsm_status_t txn_delete(lsm_txn_t *txn, const lsm_slice_t *key);
    lsm_status_t txn_commit(lsm_txn_t *txn);
    lsm_status_t txn_abort(lsm_txn_t *txn);
    bool is_open() const { return opened_; }

private:
    bool opened_{false};
};

#endif /* LSM_ENGINE_H */
