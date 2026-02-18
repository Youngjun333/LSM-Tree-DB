/**
 * reader.c — SSTable file reader.
 *
 * Assignment: Implement the SSTable reader that uses mmap for
 * read access and binary search on the sparse index for point lookups.
 */
#include "sstable.h"
#include "crc32.h"
#include <stdlib.h>
#include <string.h>

lsm_status_t sstable_reader_t::open(const char *path)
{
    /*
     * TODO 1: Open an SSTable for reading.
     *
     * Algorithm:
     *   1. mmap the entire file (read-only) via mmap_file_open()
     *   2. Read the footer from the last 48 bytes:
     *      - Verify magic number == SSTABLE_MAGIC
     *      - Extract index_offset, index_size, bloom_offset, bloom_size
     *   3. Deserialize the bloom filter from [bloom_offset..bloom_offset+bloom_size)
     *   4. Parse the index block from [index_offset..index_offset+index_size):
     *      - Read each index entry: key + block_offset + block_size
     *      - Store in r->index array, set r->index_count
     *   5. Use madvise hints:
     *      - MADV_RANDOM for the data blocks region
     *      - MADV_WILLNEED for the index and bloom regions
     *
     * Memory layout after open:
     *   r->mmap.addr points to the entire file
     *   r->bloom is initialized and ready for queries
     *   r->index[] is an array of sparse index entries
     *   r->footer has the parsed footer
     */

    if (opened_) {
        close();
    }
    (void)path;
    opened_ = false;
    return LSM_ERR_IO;
}

void sstable_reader_t::close()
{
    /*
     * TODO 2: Close the SSTable reader.
     *
     * Free index array, destroy bloom filter, close mmap file.
     */

    if (!opened_) return;
    opened_ = false;
    index.reset();
}

lsm_status_t sstable_reader_t::get(const lsm_slice_t *key,
                                   uint64_t read_seq, lsm_entry_t *out)
{
    /*
     * TODO 3: Point lookup in the SSTable.
     *
     * Algorithm:
     *   1. Check the bloom filter:
     *      if (!bloom_may_contain(&r->bloom, key->data, key->len))
     *        return LSM_ERR_NOT_FOUND;  // definitive negative
     *
     *   2. Binary search the sparse index to find the candidate data block:
     *      - Find the last index entry whose key <= target key
     *      - This gives us the block_offset and block_size
     *
     *   3. Read the data block:
     *      - The block is at r->mmap.addr + block_offset
     *      - Verify CRC32C of the block (last 4 bytes)
     *
     *   4. Linear scan within the block:
     *      - Parse entries sequentially
     *      - For each entry with matching user key:
     *        - If entry.seq_num <= read_seq:
     *          - If op == DELETE: return LSM_ERR_NOT_FOUND
     *          - Else: copy to *out, return LSM_OK
     *        - If entry.seq_num > read_seq: skip (invisible to this snapshot)
     *      - If no match found: return LSM_ERR_NOT_FOUND
     *
     * BONUS: Binary search within the block using restart points
     *   (if prefix compression with restart points is implemented in the writer)
     *
     * Why mmap instead of pread:
     *   - For point lookups, the data is likely in the page cache
     *   - mmap gives us zero-copy access (no memcpy into a buffer)
     *   - The kernel handles the page fault transparently
     *   - For cold reads, the page fault overhead is dwarfed by I/O latency
     */

    (void)key; (void)read_seq; (void)out;
    return LSM_ERR_NOT_FOUND;
}

/* ─── SSTable Iterator ─────────────────────────────────────── */

lsm_status_t sstable_iter_seek(sstable_iter_t *it, sstable_reader_t *r,
                               const lsm_slice_t *target)
{
    /*
     * TODO 4: Position the iterator at the first entry >= target.
     *
     * Algorithm:
     *   1. Binary search the index to find the starting block
     *   2. Set it->block_idx to that block index
     *   3. Scan within the block to find the first entry >= target
     *   4. Set it->entry_idx and decode the current entry
     *
     * If target is nullptr, seek to the very first entry.
     */

    (void)it; (void)r; (void)target;
    return LSM_ERR_NOT_FOUND;
}

bool sstable_iter_next(sstable_iter_t *it)
{
    /*
     * TODO 5: Advance to the next entry.
     *
     * Algorithm:
     *   1. Advance entry_idx within the current block
     *   2. If past the last entry in the current block:
     *      - Advance block_idx
     *      - If past the last block: set valid = false, return false
     *      - Reset entry_idx = 0, decode from new block
     *   3. Decode the entry at (block_idx, entry_idx) into it->current
     *   4. Return true
     *
     * This iterator is used by:
     *   - Compaction: merge-sort multiple SSTables
     *   - Range scans: iterate over a key range
     */

    (void)it;
    return false;
}

bool sstable_iter_valid(const sstable_iter_t *it)
{
    return it->valid;
}

const lsm_entry_t *sstable_iter_entry(const sstable_iter_t *it)
{
    if (it->valid) return &it->current;
    return nullptr;
}
