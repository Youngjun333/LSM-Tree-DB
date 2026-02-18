/**
 * writer.c — SSTable file writer.
 *
 * Assignment: Implement the SSTable writer that serializes sorted
 * key-value entries into the on-disk SSTable format.
 */
#include "sstable.h"
#include "crc32.h"
#include "direct_io.h"
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

lsm_status_t sstable_writer_t::open(const char *path, size_t expected_entries)
{
    /*
     * TODO 1: Open an SSTable file for writing.
     *
     * Requirements:
     *   - Open file with O_DIRECT | O_WRONLY | O_CREAT | O_TRUNC
     *   - Allocate the data block buffer (SSTABLE_BLOCK_SIZE, aligned)
     *   - Initialize the bloom filter for expected_entries
     *   - Allocate initial index_entries array (grow as needed)
     *   - Zero all counters (block_offset, file_offset, entry_count)
     */

    if (opened_) {
        abort();
    }
    (void)path; (void)expected_entries;
    opened_ = false;
    return LSM_ERR_IO;
}

lsm_status_t sstable_writer_t::add(const lsm_entry_t *entry)
{
    /*
     * TODO 2: Add a key-value entry to the SSTable.
     *
     * Entries MUST be added in sorted order (by user key, then by
     * seq_num descending). The caller is responsible for ordering.
     *
     * Algorithm:
     *   1. Calculate entry size: 4 + 4 + 8 + 1 + key_len + value_len
     *   2. If this entry won't fit in the current block:
     *      a. Flush the current block (see flush_block below)
     *      b. Record an index entry with the last key of the flushed block
     *      c. Reset block_offset to 0
     *   3. Serialize the entry into block_buf at block_offset:
     *      [key_len: 4B LE][val_len: 4B LE][seq_num: 8B LE]
     *      [op: 1B][key bytes][value bytes]
     *   4. Advance block_offset
     *   5. Add the key to the bloom filter
     *   6. Save a copy of this entry as last_entry (for index)
     *   7. Increment entry_count
     *
     * BONUS: Prefix compression
     *   Store shared prefix length with previous key to save space.
     *   Use "restart points" every 16 entries where full key is stored.
     */

    (void)entry;
    return LSM_ERR_IO;
}

/*
 * TODO 3: Implement flush_block — write the current data block to the file.
 *
 * static lsm_status_t flush_block(sstable_writer_t *w)
 *
 * Algorithm:
 *   1. Compute CRC32C over the block data [0..block_offset)
 *   2. Append CRC to the block (4 bytes at block_offset)
 *   3. Pad to DIO_ALIGNMENT boundary (zero-fill)
 *   4. Write to file at w->file_offset using pwrite() or io_uring
 *   5. Advance w->file_offset by the padded block size
 *
 * For O_DIRECT:
 *   - Both the buffer address and write size must be 4K-aligned
 *   - The block_buf is already aligned (allocated with dio_alloc_aligned)
 *   - Pad the write size up to the next 4K boundary
 */

lsm_status_t sstable_writer_t::finish()
{
    /*
     * TODO 4: Finalize the SSTable file.
     *
     * Algorithm:
     *   1. Flush the last data block (if any remaining data)
     *   2. Record the final index entry
     *   3. Write the index block:
     *      - For each index entry:
     *        [key_len: 4B][key: var][block_offset: 8B][block_size: 4B]
     *      - Record the offset and size for the footer
     *   4. Write the bloom filter:
     *      - bloom_serialize() into a buffer
     *      - Write to file
     *      - Record offset and size for footer
     *   5. Write the footer (48 bytes):
     *      [index_offset: 8B][index_size: 8B]
     *      [bloom_offset: 8B][bloom_size: 8B]
     *      [num_entries: 8B]
     *      [magic: 8B]
     *   6. fsync the file
     *   7. Close the fd
     *   8. Free the block buffer, index entries, bloom filter
     *
     * Important: The footer is ALWAYS the last 48 bytes of the file.
     * This lets the reader find it by seeking to (file_size - 48).
     */

    opened_ = false;
    return LSM_ERR_IO;
}

void sstable_writer_t::abort()
{
    /*
     * TODO 5: Abort SSTable creation and clean up.
     *
     * Close and unlink the partially written file.
     * Free all allocated resources.
     */

    if (!opened_) return;
    opened_ = false;
    block_buf.reset();
    index_entries.reset();
}
