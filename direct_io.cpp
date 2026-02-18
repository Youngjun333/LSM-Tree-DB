/**
 * direct_io.c — O_DIRECT aligned I/O and zero-copy splice().
 *
 * Assignment: Implement aligned buffer management and zero-copy
 * data transfer for the compaction and SSTable I/O paths.
 */
#include "direct_io.h"
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <errno.h>

void *dio_alloc_aligned(size_t size)
{
    /*
     * TODO 1: Allocate a page-aligned buffer for O_DIRECT I/O.
     *
     * Requirements:
     *   - Size must be rounded up to a multiple of DIO_ALIGNMENT (4096)
     *   - Use mmap(MAP_PRIVATE | MAP_ANONYMOUS) for guaranteed alignment
     *     OR use posix_memalign(&ptr, DIO_ALIGNMENT, size)
     *   - mmap is preferred because:
     *     a) Guaranteed page-aligned
     *     b) Can use madvise(MADV_HUGEPAGE) for large buffers
     *     c) Automatically zero-initialized
     *   - Return nullptr on failure
     *
     * Optional optimization:
     *   if (size >= 2*1024*1024)
     *     madvise(ptr, size, MADV_HUGEPAGE);
     */

    (void)size;
    return nullptr;
}

void dio_free_aligned(void *ptr, size_t size)
{
    /*
     * TODO 2: Free an aligned buffer.
     *
     * If you used mmap: munmap(ptr, rounded_size)
     * If you used posix_memalign: free(ptr)
     */

    (void)ptr; (void)size;
}

int dio_open(const char *path, int flags, mode_t mode)
{
    /*
     * TODO 3: Open a file with O_DIRECT for bypass of page cache.
     *
     * Requirements:
     *   - Add O_DIRECT to the flags
     *   - Add O_NOATIME to avoid updating access time (reduces metadata I/O)
     *   - If O_DIRECT fails (e.g., filesystem doesn't support it on tmpfs),
     *     fall back to opening without O_DIRECT and log a warning
     *   - Return the fd, or -1 on failure
     *
     * Why O_DIRECT:
     *   - SSTable reads: We manage our own cache (block cache), so the
     *     kernel page cache is redundant and wastes memory
     *   - WAL writes: We want writes to go directly to disk for durability,
     *     not sit in the page cache
     *   - Compaction: Streaming reads/writes where page cache thrashing hurts
     */

    (void)path; (void)flags; (void)mode;
    return -1;
}

ssize_t dio_splice(int fd_in, off_t *off_in,
                   int fd_out, off_t *off_out,
                   size_t len)
{
    /*
     * TODO 4: Zero-copy data transfer using splice().
     *
     * splice() moves data between two file descriptors without copying
     * through userspace. This is used during compaction to efficiently
     * copy SSTable blocks that don't need modification.
     *
     * Algorithm:
     *   1. Create a pipe: int pipefd[2]; pipe2(pipefd, O_NONBLOCK);
     *   2. splice data from fd_in into the pipe write end:
     *        splice(fd_in, off_in, pipefd[1], nullptr, len, SPLICE_F_MOVE)
     *   3. splice data from the pipe read end into fd_out:
     *        splice(pipefd[0], nullptr, fd_out, off_out, len, SPLICE_F_MOVE)
     *   4. Close the pipe
     *
     * Handle partial transfers: splice() may transfer fewer bytes than
     * requested. Loop until all bytes are transferred.
     *
     * SPLICE_F_MOVE hints the kernel to move pages rather than copy.
     * SPLICE_F_MORE hints that more data is coming (pipeline optimization).
     *
     * Edge cases:
     *   - If either fd doesn't support splice (returns EINVAL), fall back
     *     to read()/write() with an aligned buffer
     *   - Handle EAGAIN for non-blocking pipe
     *
     * Why splice for compaction:
     *   During leveled compaction, many SSTable blocks are copied verbatim
     *   (they don't overlap with the merge). splice() avoids copying this
     *   data through userspace entirely.
     */

    (void)fd_in; (void)off_in; (void)fd_out; (void)off_out; (void)len;
    return -1;
}
