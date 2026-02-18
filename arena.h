/**
 * arena.h — Thread-friendly bump allocator for memtables.
 */
#ifndef LSM_ARENA_H
#define LSM_ARENA_H

#include "common.h"

#include <atomic>
#include <cstddef>
#include <cstdint>

inline constexpr std::size_t ARENA_BLOCK_SIZE = 1 * 1024 * 1024;

struct arena_block_t {
    arena_block_t *next{nullptr};
    std::size_t capacity{0};
    std::atomic<std::size_t> used{0};
    alignas(LSM_CACHE_LINE) std::uint8_t data[1];
};

class arena_t {
public:
    arena_t() { (void)init(0); }
    explicit arena_t(std::size_t block_size_in) { (void)init(block_size_in); }
    ~arena_t() { destroy(); }

    arena_t(const arena_t &) = delete;
    arena_t &operator=(const arena_t &) = delete;
    arena_t(arena_t &&) = delete;
    arena_t &operator=(arena_t &&) = delete;

    arena_block_t *head{nullptr};
    std::atomic<arena_block_t *> current{nullptr};
    std::atomic<std::size_t> total_allocated{0};
    std::size_t block_size{ARENA_BLOCK_SIZE};

    lsm_status_t init(std::size_t block_size = 0);
    void destroy();
    void *alloc(std::size_t size, std::size_t align = alignof(std::max_align_t));
    std::size_t bytes_used() const;
    bool is_initialized() const { return initialized_; }

private:
    bool initialized_{false};
};

inline void *arena_alloc_default(arena_t *arena, std::size_t size) {
    return arena->alloc(size, alignof(std::max_align_t));
}

#endif /* LSM_ARENA_H */
