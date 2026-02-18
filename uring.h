/**
 * uring.h — Lightweight io_uring wrapper API.
 */
#ifndef LSM_URING_H
#define LSM_URING_H

#include "common.h"

#include <atomic>
#include <cstddef>
#include <pthread.h>
#include <sys/types.h>

#if __has_include(<liburing.h>)
#include <liburing.h>
#else
struct io_uring {
    int placeholder;
};
#endif

using lsm_io_callback_fn = void (*)(void *user_data, int result);

struct lsm_io_request_t {
    lsm_io_callback_fn callback{nullptr};
    void *user_data{nullptr};
};

class lsm_uring_t {
public:
    lsm_uring_t() { (void)init(static_cast<unsigned>(LSM_URING_QUEUE_DEPTH)); }
    explicit lsm_uring_t(unsigned queue_depth_in) { (void)init(queue_depth_in); }
    ~lsm_uring_t() { destroy(); }

    lsm_uring_t(const lsm_uring_t &) = delete;
    lsm_uring_t &operator=(const lsm_uring_t &) = delete;
    lsm_uring_t(lsm_uring_t &&) = delete;
    lsm_uring_t &operator=(lsm_uring_t &&) = delete;

    io_uring ring{};
    pthread_t reaper_thread{};
    std::atomic<std::size_t> pending{0};
    std::atomic<bool> shutdown{false};

    lsm_status_t init(unsigned queue_depth);
    void destroy();
    lsm_status_t read(int fd, void *buf, std::size_t len, off_t offset, lsm_io_callback_fn cb, void *user_data);
    lsm_status_t write(int fd, const void *buf, std::size_t len, off_t offset, lsm_io_callback_fn cb, void *user_data);
    lsm_status_t fsync(int fd, lsm_io_callback_fn cb, void *user_data);
    lsm_status_t submit();
    lsm_status_t drain();
    bool is_initialized() const { return initialized_; }

private:
    bool initialized_{false};
};

#endif /* LSM_URING_H */
