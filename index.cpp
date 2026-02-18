/**
 * index.c — SSTable sparse index and block index management.
 *
 * The index serves two roles:
 *   1. Sparse index: maps the last key of each data block to the block's
 *      file offset. Used for binary search during point lookups.
 *   2. Block index (within a data block): restart points for efficient
 *      seeking within prefix-compressed blocks.
 *
 * The sparse index is stored at the end of the SSTable file, just before
 * the bloom filter and footer. It is loaded into memory when the SSTable
 * is opened and stays resident for fast lookups.
 */
#include "sstable.h"
#include "crc32.h"
#include <stdlib.h>
#include <string.h>

/* ═══════════════════════════════════════════════════════════════
 *   PART A: Sparse Index — Built During SSTable Write
 * ═══════════════════════════════════════════════════════════════ */

/*
 * Sparse Index Entry On-Disk Format:
 *   [key_len:    4 bytes, little-endian]
 *   [key_data:   key_len bytes]
 *   [block_off:  8 bytes, little-endian]    — offset of the data block in the file
 *   [block_size: 4 bytes, little-endian]    — size of the data block in bytes
 *
 * The entire index block is:
 *   [entry_0][entry_1]...[entry_N][num_entries: 4B LE][crc32c: 4B]
 */

lsm_status_t sstable_index_init(sstable_index_entry_t **entries,
                                size_t *count, size_t *capacity)
{
    /*
     * TODO 1: Initialize the in-memory index builder.
     *
     * Requirements:
     *   - Allocate initial array of sstable_index_entry_t (e.g., 128 slots)
     *   - Set *count = 0
     *   - Set *capacity = initial size
     *   - Return LSM_ERR_NOMEM on allocation failure
     */

    (void)entries; (void)count; (void)capacity;
    return LSM_ERR_NOMEM;
}

lsm_status_t sstable_index_add(sstable_index_entry_t **entries,
                               size_t *count, size_t *capacity,
                               const uint8_t *last_key, uint32_t last_key_len,
                               uint64_t block_offset, uint32_t block_size)
{
    /*
     * TODO 2: Add an entry to the sparse index.
     *
     * Called by the SSTable writer after flushing each data block.
     *
     * Algorithm:
     *   1. If *count >= *capacity, grow the array (realloc, double capacity)
     *   2. Deep-copy last_key into a new allocation:
     *        entries[*count].last_key = malloc(last_key_len)
     *        memcpy(entries[*count].last_key, last_key, last_key_len)
     *   3. Set last_key_len, block_offset, block_size
     *   4. Increment *count
     *
     * The "last key" is the largest key in the data block. This allows
     * binary search: if target_key <= entry[i].last_key, the target
     * is in entry[i]'s block (or doesn't exist).
     */

    (void)entries; (void)count; (void)capacity;
    (void)last_key; (void)last_key_len; (void)block_offset; (void)block_size;
    return LSM_ERR_NOMEM;
}

void sstable_index_free(sstable_index_entry_t *entries, size_t count)
{
    /*
     * TODO 3: Free the index entries.
     *
     * Free each entry's last_key, then free the array.
     */

    for (size_t i = 0; i < count; i++) {
        free(entries[i].last_key);
    }
    free(entries);
}

/* ═══════════════════════════════════════════════════════════════
 *   PART B: Sparse Index — Serialization / Deserialization
 * ═══════════════════════════════════════════════════════════════ */

size_t sstable_index_serialized_size(const sstable_index_entry_t *entries,
                                     size_t count)
{
    /*
     * TODO 4: Calculate total serialized size.
     *
     * For each entry:
     *   4 (key_len) + key_len + 8 (block_offset) + 4 (block_size)
     * Plus trailer:
     *   4 (num_entries) + 4 (crc32c)
     */

    size_t total = 0;
    for (size_t i = 0; i < count; i++) {
        total += 4 + entries[i].last_key_len + 8 + 4;
    }
    total += 4 + 4;  /* num_entries + crc */
    return total;
}

lsm_status_t sstable_index_serialize(const sstable_index_entry_t *entries,
                                     size_t count,
                                     uint8_t *buf, size_t buf_len)
{
    /*
     * TODO 5: Serialize the sparse index into a buffer.
     *
     * Format (all little-endian):
     *   For each entry i in [0, count):
     *     write key_len (4B)
     *     write key_data (key_len bytes)
     *     write block_offset (8B)
     *     write block_size (4B)
     *   After all entries:
     *     write num_entries (4B)
     *     compute CRC32C over everything written so far
     *     write crc32c (4B)
     *
     * Helper macros for little-endian writes:
     *   #define WRITE_U32(buf, off, val) do { \
     *       (buf)[(off)+0] = (val) & 0xFF;          \
     *       (buf)[(off)+1] = ((val) >> 8) & 0xFF;   \
     *       (buf)[(off)+2] = ((val) >> 16) & 0xFF;  \
     *       (buf)[(off)+3] = ((val) >> 24) & 0xFF;  \
     *   } while(0)
     *
     *   #define WRITE_U64(buf, off, val) do { \
     *       WRITE_U32(buf, off, (uint32_t)(val));         \
     *       WRITE_U32(buf, (off)+4, (uint32_t)((val)>>32)); \
     *   } while(0)
     *
     * Return LSM_ERR_INVALID if buf_len < serialized_size.
     */

    (void)entries; (void)count; (void)buf; (void)buf_len;
    return LSM_ERR_INVALID;
}

lsm_status_t sstable_index_deserialize(const uint8_t *buf, size_t buf_len,
                                       sstable_index_entry_t **entries_out,
                                       size_t *count_out)
{
    /*
     * TODO 6: Deserialize a sparse index from a buffer.
     *
     * Algorithm:
     *   1. Read the last 8 bytes of buf:
     *        num_entries (4B) at buf_len - 8
     *        stored_crc (4B) at buf_len - 4
     *   2. Verify CRC32C: compute over buf[0..buf_len-4), compare to stored_crc
     *      Return LSM_ERR_CORRUPT on mismatch
     *   3. Allocate entries array of size num_entries
     *   4. Walk the buffer, reading each entry:
     *        key_len (4B), key_data (key_len B), block_offset (8B), block_size (4B)
     *        Deep-copy key_data into entries[i].last_key
     *   5. Set *entries_out and *count_out
     *
     * Helper macros for little-endian reads:
     *   #define READ_U32(buf, off) \
     *       ((uint32_t)(buf)[(off)] | ((uint32_t)(buf)[(off)+1]<<8) | \
     *        ((uint32_t)(buf)[(off)+2]<<16) | ((uint32_t)(buf)[(off)+3]<<24))
     *
     *   #define READ_U64(buf, off) \
     *       ((uint64_t)READ_U32(buf, off) | ((uint64_t)READ_U32(buf, (off)+4) << 32))
     */

    (void)buf; (void)buf_len; (void)entries_out; (void)count_out;
    return LSM_ERR_CORRUPT;
}

/* ═══════════════════════════════════════════════════════════════
 *   PART C: Binary Search on Sparse Index (used by reader)
 * ═══════════════════════════════════════════════════════════════ */

int sstable_index_search(const sstable_index_entry_t *entries,
                         size_t count,
                         const lsm_slice_t *target,
                         lsm_comparator_fn cmp)
{
    /*
     * TODO 7: Binary search the sparse index for the target key.
     *
     * Find the first index entry whose last_key >= target.
     * This is the data block that *might* contain the target key.
     *
     * Algorithm (standard lower_bound binary search):
     *   lo = 0, hi = count
     *   while lo < hi:
     *     mid = lo + (hi - lo) / 2
     *     entry_key = { entries[mid].last_key, entries[mid].last_key_len }
     *     if cmp(&entry_key, target) < 0:
     *       lo = mid + 1    // entry's last key < target, search higher
     *     else:
     *       hi = mid        // entry's last key >= target, might be the one
     *   return lo           // index of the candidate block
     *
     * Return value:
     *   - Index in [0, count) if a candidate block exists
     *   - count if target > all keys (key doesn't exist in this SSTable)
     *
     * Why "last key >= target" works:
     *   Each data block contains sorted keys [first_key..last_key].
     *   If target <= last_key, the target might be in this block.
     *   If target > last_key, the target is definitely NOT in this block.
     */

    (void)entries; (void)count; (void)target; (void)cmp;
    return -1;
}

/* ═══════════════════════════════════════════════════════════════
 *   PART D: Block-Level Restart Points (Bonus / Prefix Compression)
 * ═══════════════════════════════════════════════════════════════ */

/*
 * TODO 8 (BONUS): Implement prefix compression with restart points.
 *
 * In a data block, consecutive keys often share a long prefix.
 * Prefix compression stores:
 *   [shared_prefix_len: varint][unshared_len: varint][unshared_data]
 *   instead of the full key each time.
 *
 * Every N entries (e.g., N=16), a "restart point" stores the full key.
 * This allows binary search within a data block by jumping to restart
 * points and comparing full keys, then linear scanning from the
 * nearest restart point.
 *
 * Restart point table at the end of a data block:
 *   [restart_offset_0: 4B][restart_offset_1: 4B]...[num_restarts: 4B]
 *
 * Functions to implement:
 *   - encode_prefix_entry(prev_key, curr_key, buf) -> bytes_written
 *   - decode_prefix_entry(buf, prev_key, out_key)  -> bytes_consumed
 *   - block_seek_restart(block, target_key, cmp)    -> entry position
 *
 * This optimization can reduce SSTable size by 30-50% for keys with
 * common prefixes (e.g., "user:1001", "user:1002", "user:1003"...).
 */
