/**
 * common.h — Shared types, constants, and helpers for the LSM engine.
 */
#ifndef LSM_COMMON_H
#define LSM_COMMON_H

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>

/* ─── Status Codes ─────────────────────────────────────────── */
enum lsm_status_t {
    LSM_OK = 0,
    LSM_ERR_NOT_FOUND,
    LSM_ERR_IO,
    LSM_ERR_NOMEM,
    LSM_ERR_CORRUPT,
    LSM_ERR_FULL,
    LSM_ERR_TXN_CONFLICT,
    LSM_ERR_WAL_FULL,
    LSM_ERR_INVALID,
};

/* ─── Key-Value Slice (non-owning view) ────────────────────── */
struct lsm_slice_t {
    const std::uint8_t *data;
    std::size_t len;
};

/* ─── Internal KV Entry (stored in memtable + SSTable) ─────── */
enum lsm_op_type_t {
    LSM_OP_PUT = 0,
    LSM_OP_DELETE = 1,
};

struct lsm_entry_t {
    std::uint8_t *key;
    std::size_t key_len;
    std::uint8_t *value;
    std::size_t value_len;
    std::uint64_t seq_num;
    lsm_op_type_t op;
};

/* ─── Comparator ───────────────────────────────────────────── */
using lsm_comparator_fn = int (*)(const lsm_slice_t *a, const lsm_slice_t *b);

inline int lsm_default_cmp(const lsm_slice_t *a, const lsm_slice_t *b) {
    const std::size_t min_len = a->len < b->len ? a->len : b->len;
    const int r = std::memcmp(a->data, b->data, min_len);
    if (r != 0) return r;
    return static_cast<int>(a->len) - static_cast<int>(b->len);
}

/* ─── Configuration Constants ──────────────────────────────── */
inline constexpr std::size_t LSM_PAGE_SIZE = 4096;
inline constexpr std::size_t LSM_BLOCK_SIZE = 4 * 1024;
inline constexpr std::size_t LSM_MEMTABLE_SIZE_MB = 64;
inline constexpr int LSM_MAX_LEVELS = 7;
inline constexpr int LSM_LEVEL_RATIO = 10;
inline constexpr std::size_t LSM_BLOOM_BITS_PER_KEY = 10;
inline constexpr std::size_t LSM_WAL_SEGMENT_SIZE = 64 * 1024 * 1024;
inline constexpr std::size_t LSM_URING_QUEUE_DEPTH = 256;
inline constexpr std::size_t LSM_MAX_KEY_SIZE = 1024;
inline constexpr std::size_t LSM_MAX_VALUE_SIZE = 1024 * 1024;

/* ─── Cache Line / Alignment ───────────────────────────────── */
inline constexpr std::size_t LSM_CACHE_LINE = 64;
#define LSM_ALIGNED alignas(LSM_CACHE_LINE)
#define LSM_LIKELY(x) __builtin_expect(!!(x), 1)
#define LSM_UNLIKELY(x) __builtin_expect(!!(x), 0)

/* ─── Atomic Helpers ───────────────────────────────────────── */
#define LSM_ATOMIC_LOAD(ptr) ((ptr)->load(std::memory_order_acquire))
#define LSM_ATOMIC_STORE(ptr, val) ((ptr)->store((val), std::memory_order_release))
#define LSM_ATOMIC_CAS(ptr, expected, desired) \
    ((ptr)->compare_exchange_weak(*(expected), (desired), std::memory_order_acq_rel, std::memory_order_acquire))
#define LSM_ATOMIC_INC(ptr) ((ptr)->fetch_add(1, std::memory_order_relaxed))

#endif /* LSM_COMMON_H */
