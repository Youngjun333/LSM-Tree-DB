/**
 * compaction.c — Background compaction engine.
 *
 * Assignment: Implement leveled compaction with a K-way merge iterator
 * that uses zero-copy splice() where possible.
 */
#include "compaction.h"
#include "direct_io.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* ═══════════════════════════════════════════════════════════════
 *   PART A: K-Way Merge Iterator (Min-Heap)
 * ═══════════════════════════════════════════════════════════════ */

/* ─── Heap Helpers ────────────────────────────────────────── */

static bool heap_less(const merge_iter_t *mi, size_t a, size_t b)
{
    /*
     * TODO 1: Compare two iterators in the heap.
     *
     * Compare the current entries of iters[heap[a]] and iters[heap[b]]
     * using the comparator. Ties broken by:
     *   1. User key (ascending)
     *   2. Sequence number (descending — newer first)
     *   3. Iterator index (lower = newer level = higher priority)
     *
     * The last tiebreaker ensures that when the same key exists in
     * multiple levels, the newer version (lower level) is emitted first.
     */

    (void)mi; (void)a; (void)b;
    return false;
}

static void heap_swap(merge_iter_t *mi, size_t a, size_t b)
{
    size_t tmp = mi->heap[a];
    mi->heap[a] = mi->heap[b];
    mi->heap[b] = tmp;
}

static void heap_sift_down(merge_iter_t *mi, size_t i)
{
    /*
     * TODO 2: Standard min-heap sift-down.
     *
     * while (has children):
     *   smallest = i
     *   if left child < smallest: smallest = left
     *   if right child < smallest: smallest = right
     *   if smallest == i: break
     *   swap(i, smallest)
     *   i = smallest
     */

    (void)mi; (void)i;
}

static void heap_sift_up(merge_iter_t *mi, size_t i)
{
    /*
     * TODO 3: Standard min-heap sift-up.
     *
     * while (i > 0 && heap[i] < heap[parent(i)]):
     *   swap(i, parent)
     *   i = parent
     */

    (void)mi; (void)i;
}

/* ─── Merge Iterator API ──────────────────────────────────── */

lsm_status_t merge_iter_init(merge_iter_t *mi, sstable_iter_t *iters,
                             size_t num_iters, lsm_comparator_fn cmp)
{
    /*
     * TODO 4: Initialize the K-way merge iterator.
     *
     * Algorithm:
     *   1. Store iters, num_iters, cmp
     *   2. Allocate heap array (size num_iters)
     *   3. For each iterator that is valid:
     *      - Add its index to the heap
     *      - heap_size++
     *   4. Build the heap (sift down from heap_size/2 to 0)
     *
     * After init, the merge iterator is positioned at the smallest
     * key across all input iterators.
     */

    (void)mi; (void)iters; (void)num_iters; (void)cmp;
    return LSM_ERR_NOMEM;
}

void merge_iter_destroy(merge_iter_t *mi)
{
    free(mi->heap);
    mi->heap = nullptr;
    mi->heap_size = 0;
}

bool merge_iter_valid(const merge_iter_t *mi)
{
    return mi->heap_size > 0;
}

const lsm_entry_t *merge_iter_entry(const merge_iter_t *mi)
{
    if (mi->heap_size == 0) return nullptr;
    return sstable_iter_entry(&mi->iters[mi->heap[0]]);
}

bool merge_iter_next(merge_iter_t *mi)
{
    /*
     * TODO 5: Advance the merge iterator.
     *
     * Algorithm:
     *   1. The current smallest is at heap[0]
     *   2. Advance iters[heap[0]] via sstable_iter_next()
     *   3. If that iterator is now exhausted:
     *      - Swap heap[0] with heap[heap_size-1]
     *      - heap_size--
     *   4. Sift down from position 0
     *   5. Return (heap_size > 0)
     *
     * Time complexity: O(log K) per next() call, where K = num_iters.
     */

    (void)mi;
    return false;
}

/* ═══════════════════════════════════════════════════════════════
 *   PART B: Compaction Runner
 * ═══════════════════════════════════════════════════════════════ */

lsm_status_t compaction_run(const compaction_job_t *job, compaction_result_t *result)
{
    /*
     * TODO 6: Execute a compaction job.
     *
     * This is the main compaction routine that merges multiple input
     * SSTables into one or more output SSTables.
     *
     * Algorithm:
     *   1. Open iterators for all input SSTables, seek to start
     *   2. Initialize merge_iter with all iterators
     *   3. Open an SSTable writer for the first output file
     *   4. Iterate through the merge iterator:
     *
     *      prev_key = nullptr
     *      while merge_iter_valid(&mi):
     *        entry = merge_iter_entry(&mi)
     *
     *        // Dedup: skip older versions of the same user key
     *        if (prev_key != nullptr && same_user_key(prev_key, entry->key)):
     *          // This is an older version. Drop it IF:
     *          //   - entry->seq_num < job->oldest_snapshot
     *          //     (no active transaction can see this version)
     *          //   AND the newer version was NOT a delete
     *          // If the newer version was a delete AND seq < oldest_snapshot,
     *          // we can drop BOTH the delete tombstone and this entry.
     *          result->entries_dropped++
     *          merge_iter_next(&mi)
     *          continue
     *
     *        // Write the entry to the output SSTable
     *        sstable_writer_add(&writer, entry)
     *        prev_key = entry->key  // track for dedup
     *
     *        // If the output SSTable is getting too large, finish it
     *        // and start a new one (prevents huge files at lower levels)
     *        if (output_size > target_file_size):
     *          sstable_writer_finish(&writer)
     *          record output table
     *          open new writer
     *
     *        merge_iter_next(&mi)
     *
     *   5. Finish the last output SSTable
     *   6. Fill in result (output_tables, output_count, stats)
     *
     * Zero-copy optimization (BONUS):
     *   If a data block from an input SSTable has no overlapping keys
     *   with other input SSTables, copy it directly using splice()
     *   instead of decoding and re-encoding each entry. This is a
     *   major performance win for leveled compaction where most blocks
     *   at lower levels don't overlap with the compacting range.
     *
     * MVCC garbage collection:
     *   - Keep all versions visible to any active snapshot
     *   - job->oldest_snapshot is the seq_num of the oldest active
     *     read transaction. Versions older than this can be discarded
     *     (unless they're the only version of that key).
     *
     * Tombstone handling:
     *   - A DELETE tombstone can only be dropped if:
     *     a) There are no older versions of the key in ANY level below
     *     b) AND seq_num < oldest_snapshot
     *   - In practice, tombstones are only dropped during compaction
     *     involving the bottom level (or if we track key ranges per level)
     */

    (void)job; (void)result;
    return LSM_ERR_IO;
}
