/**
 * sstable.h — SSTable reader/writer/index types and APIs.
 */
#ifndef LSM_SSTABLE_H
#define LSM_SSTABLE_H

#include "bloom.h"
#include "common.h"
#include "mmap_file.h"

#include <cstddef>
#include <cstdint>
#include <memory>

inline constexpr std::size_t SSTABLE_BLOCK_SIZE = LSM_BLOCK_SIZE;
inline constexpr std::uint64_t SSTABLE_MAGIC = 0x4c534d535354424cULL; /* "LSMSSTBL" */

struct sstable_index_entry_t {
    std::uint8_t *last_key{nullptr};
    std::uint32_t last_key_len{0};
    std::uint64_t block_offset{0};
    std::uint32_t block_size{0};
};

struct sstable_footer_t {
    std::uint64_t index_offset{0};
    std::uint64_t index_size{0};
    std::uint64_t bloom_offset{0};
    std::uint64_t bloom_size{0};
    std::uint64_t num_entries{0};
    std::uint64_t magic{SSTABLE_MAGIC};
};

class sstable_writer_t {
public:
    sstable_writer_t() = default;
    sstable_writer_t(const char *path_in, std::size_t expected_entries_in) {
        (void)open(path_in, expected_entries_in);
    }
    ~sstable_writer_t() { abort(); }

    sstable_writer_t(const sstable_writer_t &) = delete;
    sstable_writer_t &operator=(const sstable_writer_t &) = delete;
    sstable_writer_t(sstable_writer_t &&) = delete;
    sstable_writer_t &operator=(sstable_writer_t &&) = delete;

    int fd{-1};
    char path[512]{};
    std::unique_ptr<std::uint8_t[]> block_buf{};
    std::size_t block_offset{0};
    std::uint64_t file_offset{0};
    std::uint64_t entry_count{0};
    bloom_filter_t bloom{};
    std::unique_ptr<sstable_index_entry_t[]> index_entries{};
    std::size_t index_count{0};
    std::size_t index_capacity{0};
    lsm_entry_t last_entry{};
    bool has_last_entry{false};

    lsm_status_t open(const char *path, std::size_t expected_entries);
    lsm_status_t add(const lsm_entry_t *entry);
    lsm_status_t finish();
    void abort();
    bool is_open() const { return opened_; }

private:
    bool opened_{false};
};

class sstable_reader_t {
public:
    sstable_reader_t() = default;
    explicit sstable_reader_t(const char *path_in) { (void)open(path_in); }
    ~sstable_reader_t() { close(); }

    sstable_reader_t(const sstable_reader_t &) = delete;
    sstable_reader_t &operator=(const sstable_reader_t &) = delete;
    sstable_reader_t(sstable_reader_t &&) = delete;
    sstable_reader_t &operator=(sstable_reader_t &&) = delete;

    mmap_file_t mmap{};
    sstable_footer_t footer{};
    bloom_filter_t bloom{};
    std::unique_ptr<sstable_index_entry_t[]> index{};
    std::size_t index_count{0};

    lsm_status_t open(const char *path);
    void close();
    lsm_status_t get(const lsm_slice_t *key, std::uint64_t read_seq, lsm_entry_t *out);
    bool is_open() const { return opened_; }

private:
    bool opened_{false};
};

struct sstable_iter_t {
    sstable_reader_t *reader{nullptr};
    std::size_t block_idx{0};
    std::size_t entry_idx{0};
    bool valid{false};
    lsm_entry_t current{};
};

/* Iterator */
lsm_status_t sstable_iter_seek(sstable_iter_t *it, sstable_reader_t *r, const lsm_slice_t *target);
bool sstable_iter_next(sstable_iter_t *it);
bool sstable_iter_valid(const sstable_iter_t *it);
const lsm_entry_t *sstable_iter_entry(const sstable_iter_t *it);

/* Sparse index helpers (index.cpp) */
lsm_status_t sstable_index_init(sstable_index_entry_t **entries, std::size_t *count, std::size_t *capacity);
lsm_status_t sstable_index_add(sstable_index_entry_t **entries, std::size_t *count, std::size_t *capacity,
                               const std::uint8_t *last_key, std::uint32_t last_key_len,
                               std::uint64_t block_offset, std::uint32_t block_size);
void sstable_index_free(sstable_index_entry_t *entries, std::size_t count);
std::size_t sstable_index_serialized_size(const sstable_index_entry_t *entries, std::size_t count);
lsm_status_t sstable_index_serialize(const sstable_index_entry_t *entries, std::size_t count,
                                     std::uint8_t *buf, std::size_t buf_len);
lsm_status_t sstable_index_deserialize(const std::uint8_t *buf, std::size_t buf_len,
                                       sstable_index_entry_t **entries_out, std::size_t *count_out);
int sstable_index_search(const sstable_index_entry_t *entries, std::size_t count,
                         const lsm_slice_t *target, lsm_comparator_fn cmp);

#endif /* LSM_SSTABLE_H */
