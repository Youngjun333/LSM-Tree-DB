/**
 * mvcc.h — Snapshot-based MVCC primitives.
 */
#ifndef LSM_MVCC_H
#define LSM_MVCC_H

#include "common.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <pthread.h>

inline constexpr std::size_t MVCC_MAX_SNAPSHOTS = 4096;

struct lsm_txn_t {
    std::uint64_t txn_id{0};
    std::uint64_t read_seq{0};
    std::uint64_t write_seq{0};
    bool read_only{false};
    bool committed{false};
};

class mvcc_t {
public:
    mvcc_t() { (void)init(); }
    ~mvcc_t() { destroy(); }

    mvcc_t(const mvcc_t &) = delete;
    mvcc_t &operator=(const mvcc_t &) = delete;
    mvcc_t(mvcc_t &&) = delete;
    mvcc_t &operator=(mvcc_t &&) = delete;

    std::atomic<std::uint64_t> next_seq{1};
    std::atomic<std::uint64_t> next_txn_id{1};
    std::atomic<std::size_t> snapshot_count{0};
    pthread_rwlock_t snapshot_lock{};
    std::uint64_t active_snapshots[MVCC_MAX_SNAPSHOTS]{};

    lsm_status_t init();
    void destroy();
    lsm_status_t begin(lsm_txn_t *txn, bool read_only);
    std::uint64_t alloc_seq();
    lsm_status_t commit(lsm_txn_t *txn);
    lsm_status_t abort(lsm_txn_t *txn);
    std::uint64_t oldest_snapshot() const;
    bool is_initialized() const { return initialized_; }

private:
    bool initialized_{false};
};

#endif /* LSM_MVCC_H */
