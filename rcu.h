/**
 * rcu.h — Epoch-based read-copy-update primitives.
 */
#ifndef LSM_RCU_H
#define LSM_RCU_H

#include "common.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <pthread.h>

inline constexpr std::size_t RCU_MAX_THREADS = 256;
inline constexpr std::size_t RCU_NUM_EPOCHS = 3;

using rcu_free_fn = void (*)(void *ptr);

struct LSM_ALIGNED rcu_thread_slot_t {
    std::atomic<std::uint64_t> epoch{0};
};

struct rcu_deferred_free_t {
    void *ptr{nullptr};
    rcu_free_fn free_fn{nullptr};
    std::uint64_t epoch{0};
    rcu_deferred_free_t *next{nullptr};
};

class rcu_t {
public:
    rcu_t() { (void)init(); }
    ~rcu_t() { destroy(); }

    rcu_t(const rcu_t &) = delete;
    rcu_t &operator=(const rcu_t &) = delete;
    rcu_t(rcu_t &&) = delete;
    rcu_t &operator=(rcu_t &&) = delete;

    std::atomic<std::uint64_t> global_epoch{1};
    std::atomic<std::size_t> thread_count{0};
    rcu_thread_slot_t threads[RCU_MAX_THREADS]{};
    rcu_deferred_free_t *defer_lists[RCU_NUM_EPOCHS]{};
    pthread_mutex_t defer_lock{};

    lsm_status_t init();
    void destroy();
    int thread_register();
    void read_lock(int slot);
    void read_unlock(int slot);
    void defer_free(void *ptr, rcu_free_fn free_fn);
    void synchronize();
    bool is_initialized() const { return initialized_; }

private:
    bool initialized_{false};
};

#endif /* LSM_RCU_H */
