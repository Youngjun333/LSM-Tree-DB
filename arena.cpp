/**
 * arena.c — Bump-pointer arena allocator implementation.
 *
 * Assignment: Implement a thread-safe arena allocator that uses mmap
 * for backing memory and atomic operations for the bump pointer.
 */
#include "arena.h"
#include <sys/mman.h>
#include <stdlib.h>
#include <assert.h>

/* ─── Internal: Allocate a new block from the OS ──────────── */
static arena_block_t *arena_new_block(size_t capacity)
{
    /*
     * TODO 1: Allocate a new arena block using mmap.
     *
     * Requirements:
     *   - Use mmap(MAP_PRIVATE | MAP_ANONYMOUS) to get memory
     *   - Total mmap size = sizeof(arena_block_t) + capacity
     *   - Consider using MAP_HUGETLB for blocks >= 2MB (optional perf boost)
     *   - Initialize the block's fields: next = nullptr, capacity, used = 0
     *   - Return nullptr on mmap failure (check MAP_FAILED)
     *
     * Hints:
     *   - mmap(nullptr, size, PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0)
     *   - atomic_init(&block->used, 0)
     */

    (void)capacity;
    return nullptr;
}

/* ─── Internal: Free a block back to the OS ───────────────── */
static void arena_free_block(arena_block_t *block)
{
    /*
     * TODO 2: Unmap the block.
     *
     * Requirements:
     *   - Use munmap with the correct size (sizeof(arena_block_t) + block->capacity)
     */

    (void)block;
}

/* ─── Public API ──────────────────────────────────────────── */

lsm_status_t arena_t::init(size_t block_size)
{
    /*
     * TODO 3: Initialize the arena.
     *
     * Requirements:
     *   - If block_size == 0, use ARENA_BLOCK_SIZE as default
     *   - Allocate the first block via arena_new_block()
     *   - Set arena->head and arena->current to this first block
     *   - Initialize total_allocated to 0
     *   - Return LSM_ERR_NOMEM if block allocation fails
     */

    (void)block_size;
    if (initialized_) {
        destroy();
    }
    initialized_ = false;
    return LSM_ERR_NOMEM;
}

void arena_t::destroy()
{
    /*
     * TODO 4: Free all blocks in the arena.
     *
     * Requirements:
     *   - Walk the linked list starting from arena->head
     *   - Free each block with arena_free_block()
     *   - Set arena->head and arena->current to nullptr
     *
     * Note: This is the only "free" operation. Individual allocations
     *       are never freed — only the entire arena at once.
     */

    if (!initialized_) return;
    initialized_ = false;
}

void *arena_t::alloc(size_t size, size_t align)
{
    /*
     * TODO 5: Allocate memory from the arena (LOCK-FREE).
     *
     * This is the critical hot-path allocation function. It must be
     * thread-safe using only atomic operations (no mutexes).
     *
     * Algorithm:
     *   1. Load the current block pointer (atomic acquire)
     *   2. Compute aligned offset:
     *        offset = ALIGN_UP(block->used, align)
     *        new_used = offset + size
     *   3. If new_used <= block->capacity:
     *        - CAS block->used from offset to new_used
     *        - If CAS succeeds: return &block->data[offset]
     *        - If CAS fails: retry from step 2 (another thread raced us)
     *   4. If new_used > block->capacity (block is full):
     *        - Allocate a new block via arena_new_block()
     *        - Link it: new_block->next = current_block (for cleanup)
     *        - CAS arena->current from current_block to new_block
     *        - If CAS fails, another thread already added a block — free ours
     *          and retry from step 1
     *        - If CAS succeeds, retry allocation on the new block
     *
     * Hints:
     *   - #define ALIGN_UP(x, a) (((x) + (a) - 1) & ~((a) - 1))
     *   - Use atomic_compare_exchange_weak for the CAS operations
     *   - atomic_fetch_add is simpler but can waste space on CAS failure
     *   - Update arena->total_allocated on success
     */

    (void)size;
    (void)align;
    return nullptr;
}

size_t arena_t::bytes_used() const
{
    return total_allocated.load(std::memory_order_relaxed);
}
