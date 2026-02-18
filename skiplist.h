/**
 * skiplist.h — Concurrent skip list APIs.
 */
#ifndef LSM_SKIPLIST_H
#define LSM_SKIPLIST_H

#include "arena.h"
#include "common.h"

#include <atomic>
#include <cstddef>
#include <cstdint>

inline constexpr int SKIPLIST_MAX_HEIGHT = 16;
inline constexpr int SKIPLIST_BRANCHING = 4;

struct skiplist_node_t {
    lsm_entry_t entry{};
    int height{1};
    std::atomic<skiplist_node_t *> next[SKIPLIST_MAX_HEIGHT]{};
};

class skiplist_t {
public:
    skiplist_t() = default;
    skiplist_t(arena_t *arena_in, lsm_comparator_fn cmp_in) { (void)init(arena_in, cmp_in); }

    skiplist_node_t *head{nullptr};
    arena_t *arena{nullptr};
    lsm_comparator_fn cmp{nullptr};
    std::atomic<int> max_height{1};
    std::atomic<std::size_t> count{0};
    std::atomic<std::size_t> mem_usage{0};

    lsm_status_t init(arena_t *arena, lsm_comparator_fn cmp);
    lsm_status_t insert(const lsm_entry_t *entry);
    lsm_status_t get(const lsm_slice_t *key, std::uint64_t read_seq, lsm_entry_t *out) const;
    std::size_t memory_usage() const;
    std::size_t size() const;
    bool is_initialized() const { return initialized_; }

private:
    bool initialized_{false};
};

struct skiplist_iter_t {
    const skiplist_t *sl{nullptr};
    skiplist_node_t *current{nullptr};
};

void skiplist_iter_seek(skiplist_iter_t *it, const skiplist_t *sl, const lsm_slice_t *target);
bool skiplist_iter_next(skiplist_iter_t *it);
bool skiplist_iter_valid(const skiplist_iter_t *it);
const lsm_entry_t *skiplist_iter_entry(const skiplist_iter_t *it);

#endif /* LSM_SKIPLIST_H */
