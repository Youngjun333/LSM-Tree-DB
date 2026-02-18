/**
 * slab.c — Lock-free slab allocator for fixed-size objects.
 *
 * Assignment: Implement a slab allocator with a lock-free free list
 * using atomic CAS operations (Treiber stack pattern).
 */
#include "slab.h"
#include <sys/mman.h>
#include <assert.h>

/* ─── Internal: Allocate and initialize a new slab page ───── */
static slab_page_t *slab_new_page(size_t obj_size, size_t page_objs)
{
    /*
     * TODO 1: Allocate a slab page and thread all slots into a free list.
     *
     * Requirements:
     *   - mmap enough memory for sizeof(slab_page_t) + (obj_size * page_objs)
     *   - Ensure obj_size >= sizeof(slab_free_node_t) so we can embed the
     *     free-list pointer inside each free slot
     *   - Initialize each slot as a slab_free_node_t pointing to the next slot
     *   - The last slot's next pointer should be nullptr
     *   - Return the page with capacity set
     *
     * Memory layout of page->data:
     *   [ slot0 | slot1 | slot2 | ... | slotN ]
     *   Each free slot contains: { .next = &slot[i+1] }
     */

    (void)obj_size;
    (void)page_objs;
    return nullptr;
}

lsm_status_t slab_t::init(size_t obj_size, size_t page_objs)
{
    /*
     * TODO 2: Initialize the slab.
     *
     * Requirements:
     *   - Ensure obj_size >= sizeof(slab_free_node_t) (round up if needed)
     *   - Allocate the first page via slab_new_page()
     *   - Set free_list head to the first slot of the first page
     *   - Initialize allocated count to 0
     */

    (void)obj_size;
    (void)page_objs;
    if (initialized_) {
        destroy();
    }
    initialized_ = false;
    return LSM_ERR_NOMEM;
}

void slab_t::destroy()
{
    /*
     * TODO 3: Free all slab pages via munmap.
     *
     * Walk the pages linked list, munmap each one.
     */

    if (!initialized_) return;
    initialized_ = false;
}

void *slab_t::alloc()
{
    /*
     * TODO 4: Pop an object from the free list (LOCK-FREE).
     *
     * This follows the Treiber stack pop pattern:
     *
     *   loop:
     *     head = atomic_load(&slab->free_list)
     *     if (head == nullptr):
     *       // Free list exhausted — allocate a new page
     *       new_page = slab_new_page(...)
     *       // Append new page's free list to the slab's free list
     *       // (find tail of new page's list, point it to current head)
     *       // CAS slab->free_list from head to new_page's first slot
     *       // If CAS fails, retry
     *       continue
     *     next = head->next
     *     if CAS(&slab->free_list, head, next):
     *       atomic_fetch_add(&slab->allocated, 1)
     *       return (void *)head
     *     // CAS failed, another thread popped — retry
     *
     * ABA Problem Note:
     *   The simple Treiber stack here is susceptible to ABA. For this
     *   assignment, this is acceptable. In production, you'd use either:
     *     - Tagged pointers (pack a counter in unused high bits)
     *     - Hazard pointers
     *     - Epoch-based reclamation
     *   Document which approach you'd choose and why in a comment.
     */

    return nullptr;
}

void slab_t::free(void *ptr)
{
    /*
     * TODO 5: Push an object back onto the free list (LOCK-FREE).
     *
     * Treiber stack push pattern:
     *
     *   node = (slab_free_node_t *)ptr
     *   loop:
     *     head = atomic_load(&slab->free_list)
     *     node->next = head
     *     if CAS(&slab->free_list, head, node):
     *       atomic_fetch_sub(&slab->allocated, 1)
     *       return
     *     // CAS failed — retry
     *
     * Note: Consider adding a debug-mode poison pattern (e.g., fill
     *       the freed memory with 0xDEADBEEF) to catch use-after-free.
     */

    (void)ptr;
}
