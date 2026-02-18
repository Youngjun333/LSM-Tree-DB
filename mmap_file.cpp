/**
 * mmap_file.c — Memory-mapped file management.
 *
 * Assignment: Implement mmap-based file access with proper
 * madvise hints for different access patterns.
 */
#include "mmap_file.h"
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

lsm_status_t mmap_file_t::open(const char *path, bool read_only)
{
    /*
     * TODO 1: Open and mmap a file.
     *
     * Requirements:
     *   - Open the file with appropriate flags (O_RDONLY or O_RDWR)
     *   - fstat() to get the file size
     *   - mmap with:
     *       prot = PROT_READ (or | PROT_WRITE if !read_only)
     *       flags = MAP_SHARED (changes visible to other processes)
     *              or MAP_PRIVATE (copy-on-write, for read-only)
     *   - Use MAP_POPULATE to pre-fault pages (optional, helps for
     *     SSTable index files that will be accessed immediately)
     *   - Store addr, length, fd, read_only in the mmap_file_t
     *   - Return LSM_ERR_IO on any failure
     *
     * Performance consideration:
     *   For SSTable data files, use mmap + madvise(MADV_RANDOM)
     *   For SSTable index files, use mmap + madvise(MADV_WILLNEED)
     */

    if (opened_) {
        close();
    }
    (void)path; (void)read_only;
    opened_ = false;
    return LSM_ERR_IO;
}

void mmap_file_t::close()
{
    /*
     * TODO 2: Unmap and close the file.
     *
     * Call munmap(mf->addr, mf->length), then close(mf->fd).
     * Zero out the struct fields.
     */

    if (!opened_) return;
    opened_ = false;
    addr = nullptr;
    length = 0;
    fd = -1;
}

lsm_status_t mmap_file_t::advise_sequential()
{
    /*
     * TODO 3: Hint sequential access pattern.
     *
     * madvise(mf->addr, mf->length, MADV_SEQUENTIAL)
     *
     * This tells the kernel to aggressively read-ahead and free
     * pages after they've been read. Used during compaction scans.
     */

    return LSM_ERR_IO;
}

lsm_status_t mmap_file_t::advise_random()
{
    /*
     * TODO 4: Hint random access pattern.
     *
     * madvise(mf->addr, mf->length, MADV_RANDOM)
     *
     * Disables read-ahead since point lookups won't benefit from it.
     * Used for SSTable data files during get() operations.
     */

    return LSM_ERR_IO;
}

lsm_status_t mmap_file_t::advise_willneed(off_t offset, size_t len)
{
    /*
     * TODO 5: Pre-fault specific pages into memory.
     *
     * madvise(mf->addr + offset, len, MADV_WILLNEED)
     *
     * Used to prefetch SSTable index blocks or bloom filter data
     * when an SSTable is first opened.
     *
     * Validate that offset + len <= mf->length.
     */

    (void)offset; (void)len;
    return LSM_ERR_IO;
}
