/**
 * mmap_file.h — Memory-mapped file helpers.
 */
#ifndef LSM_MMAP_FILE_H
#define LSM_MMAP_FILE_H

#include "common.h"

#include <cstddef>
#include <sys/types.h>

class mmap_file_t {
public:
    mmap_file_t() = default;
    mmap_file_t(const char *path, bool read_only_in = true) { (void)open(path, read_only_in); }
    ~mmap_file_t() { close(); }

    mmap_file_t(const mmap_file_t &) = delete;
    mmap_file_t &operator=(const mmap_file_t &) = delete;
    mmap_file_t(mmap_file_t &&) = delete;
    mmap_file_t &operator=(mmap_file_t &&) = delete;

    void *addr{nullptr};
    std::size_t length{0};
    int fd{-1};
    bool read_only{true};

    lsm_status_t open(const char *path, bool read_only);
    void close();
    lsm_status_t advise_sequential();
    lsm_status_t advise_random();
    lsm_status_t advise_willneed(off_t offset, std::size_t len);
    bool is_open() const { return opened_; }

private:
    bool opened_{false};
};

#endif /* LSM_MMAP_FILE_H */
