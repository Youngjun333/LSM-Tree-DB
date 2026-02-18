/**
 * wal.c — Write-Ahead Log implementation.
 *
 * Assignment: Implement a crash-safe WAL using io_uring for async writes
 * and O_DIRECT for bypassing the page cache.
 */
#include "wal.h"
#include "crc32.h"
#include "direct_io.h"
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

/* ─── WAL Segment File Naming ─────────────────────────────── */
static void wal_segment_path(char *buf, size_t buf_len,
                             const char *dir, uint64_t segment_id)
{
    snprintf(buf, buf_len, "%s/wal_%08llu.log", dir, static_cast<unsigned long long>(segment_id));
}

/* ─── Public API ──────────────────────────────────────────── */

lsm_status_t wal_t::open(const char *dir, uint64_t segment_id,
                         lsm_uring_t *uring)
{
    /*
     * TODO 1: Open a WAL segment file for writing.
     *
     * Requirements:
     *   - Construct the segment path: dir/wal_00000001.log
     *   - Open with O_DIRECT | O_WRONLY | O_CREAT | O_APPEND
     *     via dio_open()
     *   - Allocate an aligned write buffer (e.g., 256KB) via dio_alloc_aligned()
     *   - Initialize buf_offset = 0
     *   - Initialize the flush_lock mutex
     *   - Store the uring pointer
     *
     * Why O_DIRECT for WAL:
     *   We need writes to hit the disk, not sit in the page cache.
     *   Combined with fsync (via io_uring), this gives us durability.
     *
     * Why a write buffer (not writing each record directly):
     *   O_DIRECT requires 4K-aligned writes. Individual WAL records
     *   are typically 50-500 bytes. We batch records in a buffer and
     *   flush the buffer (padded to 4K) when:
     *     a) The buffer is full
     *     b) wal_sync() is called
     *     c) The memtable is being flushed
     */

    if (opened_) {
        close();
    }
    (void)dir; (void)segment_id; (void)uring;
    opened_ = false;
    return LSM_ERR_IO;
}

void wal_t::close()
{
    /*
     * TODO 2: Flush remaining buffer, sync, and close.
     *
     * Requirements:
     *   - Flush any remaining data in the write buffer
     *   - fsync the file
     *   - Close the fd
     *   - Free the write buffer
     *   - Destroy the mutex
     */

    if (!opened_) return;
    opened_ = false;
    write_buf.reset();
    fd = -1;
}

lsm_status_t wal_t::append(const lsm_entry_t *entry)
{
    /*
     * TODO 3: Append a WAL record to the write buffer.
     *
     * Record format (little-endian):
     *   Offset  Size  Field
     *   0       4     CRC32C (of everything after this field)
     *   4       4     Total record length (excluding CRC)
     *   8       8     Sequence number
     *   16      1     Operation type (0=PUT, 1=DELETE)
     *   17      4     Key length
     *   21      4     Value length (0 for DELETE)
     *   25      var   Key data
     *   25+kl   var   Value data
     *
     * Algorithm:
     *   1. Calculate total record size = WAL_RECORD_HEADER_SIZE + key_len + value_len
     *   2. Check if record fits in the remaining buffer space
     *      - If not, flush the current buffer (wal_sync) and reset offset
     *   3. Serialize the record into wal->write_buf at buf_offset
     *   4. Compute CRC32C over bytes [4..end] and write it at offset 0
     *   5. Advance buf_offset by record_size
     *
     * Thread safety:
     *   - Use atomic CAS on buf_offset to reserve space (lock-free fast path)
     *   - OR use the flush_lock mutex (simpler, acceptable for WAL since
     *     it's sequential anyway)
     *
     * Note: This function returns after the data is in the buffer,
     *       NOT after it's on disk. Call wal_sync() for durability.
     */

    (void)entry;
    return LSM_ERR_IO;
}

lsm_status_t wal_t::sync()
{
    /*
     * TODO 4: Flush the write buffer to disk and fsync.
     *
     * Algorithm:
     *   1. Lock flush_lock
     *   2. Snapshot buf_offset, reset it to 0
     *   3. Pad the data to a multiple of DIO_ALIGNMENT (4096)
     *      - Fill padding bytes with zeros
     *   4. Submit async write via lsm_uring_write()
     *   5. Submit async fsync via lsm_uring_fsync()
     *      - OR chain them with IOSQE_IO_LINK
     *   6. Submit the ring: lsm_uring_submit()
     *   7. Optionally wait for completion (lsm_uring_drain)
     *      depending on durability requirements
     *   8. Unlock flush_lock
     *
     * Double-buffer optimization (BONUS):
     *   Use two buffers and swap them. While one is being flushed
     *   to disk (async), new writes go into the other buffer.
     *   This avoids blocking writers during flush.
     *
     * Group commit optimization (BONUS):
     *   Multiple threads calling wal_sync() concurrently can be
     *   batched — only one thread does the actual flush, and the
     *   others wait on a futex/condvar for it to complete.
     */

    return LSM_ERR_IO;
}

lsm_status_t wal_replay(const char *path, wal_replay_fn cb, void *ctx)
{
    /*
     * TODO 5: Replay a WAL segment for crash recovery.
     *
     * Algorithm:
     *   1. Open the file (regular read, no O_DIRECT needed)
     *   2. Read the entire file into memory (or mmap it)
     *   3. Parse records sequentially:
     *      a. Read CRC32C (4 bytes) and record length (4 bytes)
     *      b. Read the full record (length bytes)
     *      c. Verify CRC32C — if mismatch, stop (truncated write)
     *      d. Deserialize the entry fields
     *      e. Call cb(entry, ctx)
     *   4. Close the file
     *
     * Handling corruption:
     *   - A CRC mismatch at the end of the file means the last write
     *     was interrupted (crash). This is expected; stop replaying.
     *   - A CRC mismatch in the middle of the file is a serious
     *     corruption — log an error and return LSM_ERR_CORRUPT.
     *
     * The replay callback is expected to insert each entry into the
     * new memtable, rebuilding the in-memory state.
     */

    (void)path; (void)cb; (void)ctx;
    return LSM_ERR_IO;
}

lsm_status_t wal_t::rotate()
{
    /*
     * TODO 6: Rotate to a new WAL segment.
     *
     * Called when the current memtable is full and being flushed.
     *
     * Algorithm:
     *   1. Sync the current segment (wal_sync)
     *   2. Close the current fd
     *   3. Increment segment_id
     *   4. Open a new segment file
     *   5. Reset buf_offset
     *
     * The old segment file is NOT deleted here — it's deleted after
     * the corresponding SSTable flush completes successfully.
     */

    opened_ = false;
    return LSM_ERR_IO;
}
