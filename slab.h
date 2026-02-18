/**
 * slab.h — Fixed-size lock-free slab allocator.
 */
#ifndef LSM_SLAB_H
#define LSM_SLAB_H

#include "common.h"

#include <atomic>
#include <cstddef>
#include <cstdint>

struct slab_free_node_t {
    slab_free_node_t *next;
};

struct slab_page_t {
    slab_page_t *next{nullptr};
    std::size_t capacity{0};
    alignas(LSM_CACHE_LINE) std::uint8_t data[1];
};

class slab_t {
public:
    slab_t() = default;
    slab_t(std::size_t obj_size_in, std::size_t page_objs_in) { (void)init(obj_size_in, page_objs_in); }
    ~slab_t() { destroy(); }

    slab_t(const slab_t &) = delete;
    slab_t &operator=(const slab_t &) = delete;
    slab_t(slab_t &&) = delete;
    slab_t &operator=(slab_t &&) = delete;

    slab_page_t *pages{nullptr};
    std::atomic<slab_free_node_t *> free_list{nullptr};
    std::atomic<std::size_t> allocated{0};
    std::size_t obj_size{0};
    std::size_t page_objs{0};

    lsm_status_t init(std::size_t obj_size, std::size_t page_objs);
    void destroy();
    void *alloc();
    void free(void *ptr);
    bool is_initialized() const { return initialized_; }

private:
    bool initialized_{false};
};

#endif /* LSM_SLAB_H */
