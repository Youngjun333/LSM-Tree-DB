/**
 * wal.h — Write-ahead log interfaces.
 */
#ifndef LSM_WAL_H
#define LSM_WAL_H

#include "common.h"
#include "uring.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <pthread.h>

inline constexpr std::size_t WAL_WRITE_BUFFER_SIZE = 256 * 1024;
inline constexpr std::size_t WAL_RECORD_HEADER_SIZE = 25;

using wal_replay_fn = lsm_status_t (*)(const lsm_entry_t *entry, void *ctx);

class wal_t {
public:
    wal_t() = default;
    wal_t(const char *dir_in, std::uint64_t segment_id_in, lsm_uring_t *uring_in) {
        (void)open(dir_in, segment_id_in, uring_in);
    }
    ~wal_t() { close(); }

    wal_t(const wal_t &) = delete;
    wal_t &operator=(const wal_t &) = delete;
    wal_t(wal_t &&) = delete;
    wal_t &operator=(wal_t &&) = delete;

    int fd{-1};
    std::uint64_t segment_id{0};
    char dir[256]{};
    std::unique_ptr<std::uint8_t[]> write_buf{};
    std::size_t write_buf_size{WAL_WRITE_BUFFER_SIZE};
    std::atomic<std::size_t> buf_offset{0};
    pthread_mutex_t flush_lock{};
    lsm_uring_t *uring{nullptr};

    lsm_status_t open(const char *dir, std::uint64_t segment_id, lsm_uring_t *uring);
    void close();
    lsm_status_t append(const lsm_entry_t *entry);
    lsm_status_t sync();
    lsm_status_t rotate();
    bool is_open() const { return opened_; }

private:
    bool opened_{false};
};
lsm_status_t wal_replay(const char *path, wal_replay_fn cb, void *ctx);

#endif /* LSM_WAL_H */
