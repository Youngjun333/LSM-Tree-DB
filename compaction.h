/**
 * compaction.h — Merge iterator + compaction runner interfaces.
 */
#ifndef LSM_COMPACTION_H
#define LSM_COMPACTION_H

#include "common.h"
#include "sstable.h"

#include <cstddef>
#include <cstdint>

struct merge_iter_t {
    sstable_iter_t *iters{nullptr};
    std::size_t num_iters{0};
    std::size_t *heap{nullptr};
    std::size_t heap_size{0};
    lsm_comparator_fn cmp{nullptr};
};

struct compaction_job_t {
    const char **input_paths{nullptr};
    std::size_t input_count{0};
    const char *output_dir{nullptr};
    std::size_t target_file_size{64 * 1024 * 1024};
    std::uint64_t oldest_snapshot{0};
};

struct compaction_result_t {
    char **output_tables{nullptr};
    std::size_t output_count{0};
    std::uint64_t entries_in{0};
    std::uint64_t entries_out{0};
    std::uint64_t entries_dropped{0};
};

lsm_status_t merge_iter_init(merge_iter_t *mi, sstable_iter_t *iters, std::size_t num_iters, lsm_comparator_fn cmp);
void merge_iter_destroy(merge_iter_t *mi);
bool merge_iter_valid(const merge_iter_t *mi);
const lsm_entry_t *merge_iter_entry(const merge_iter_t *mi);
bool merge_iter_next(merge_iter_t *mi);
lsm_status_t compaction_run(const compaction_job_t *job, compaction_result_t *result);

#endif /* LSM_COMPACTION_H */
