/**
 * rcu.c — Epoch-based Read-Copy-Update implementation.
 *
 * Assignment: Implement RCU for safe concurrent access to shared
 * data structures (SSTable list, level metadata) without blocking readers.
 *
 * Key insight: Readers are NEVER blocked. Writers do all the work
 * to ensure safe memory reclamation.
 */
#include "rcu.h"
#include <stdlib.h>
#include <assert.h>

lsm_status_t rcu_t::init()
{
    /*
     * TODO 1: Initialize the RCU subsystem.
     *
     * Requirements:
     *   - Set global_epoch = 1
     *   - Zero all thread slots (epoch = 0 means "not in critical section")
     *   - Set thread_count = 0
     *   - nullptr all defer_lists
     *   - Initialize defer_lock mutex
     *
     * Cache line padding:
     *   Each thread slot is padded to a cache line (64 bytes) to prevent
     *   false sharing. When thread A updates its epoch, it should NOT
     *   invalidate the cache line holding thread B's epoch.
     */

    if (initialized_) {
        destroy();
    }
    initialized_ = false;
    return LSM_ERR_NOMEM;
}

void rcu_t::destroy()
{
    /*
     * TODO 2: Destroy the RCU subsystem.
     *
     * Free all deferred objects in all defer_lists.
     * Destroy the mutex.
     */

    if (!initialized_) return;
    initialized_ = false;
}

int rcu_t::thread_register()
{
    /*
     * TODO 3: Register a thread for RCU.
     *
     * Atomically increment thread_count and return the index.
     * Assert that we haven't exceeded RCU_MAX_THREADS.
     *
     * In production, you'd use a more sophisticated thread ID scheme
     * (e.g., pthread_key for automatic deregistration).
     */

    return -1;
}

void rcu_t::read_lock(int slot)
{
    /*
     * TODO 4: Enter a read-side critical section (LOCK-FREE).
     *
     * This is the MOST performance-critical function in the engine.
     * Every single read operation calls this.
     *
     * Algorithm:
     *   1. Read the global epoch:
     *        uint64_t ge = atomic_load_explicit(&rcu->global_epoch, memory_order_acquire);
     *   2. Store it in our thread slot:
     *        atomic_store_explicit(&rcu->threads[slot].epoch, ge, memory_order_release);
     *
     * That's it. Two atomic operations. No CAS, no locks.
     *
     * Why this works:
     *   By recording the current epoch, we signal to writers that we
     *   are reading data that was valid at this epoch. Writers won't
     *   free data from this epoch until we release (set epoch = 0).
     *
     * Memory ordering:
     *   - The acquire on global_epoch ensures we see the latest epoch
     *   - The release on our slot ensures the write is visible to
     *     other threads (specifically, the writer doing synchronize)
     *   - A fence (atomic_thread_fence(memory_order_seq_cst)) after
     *     the store provides even stronger guarantees but may be overkill
     */

    (void)slot;
}

void rcu_t::read_unlock(int slot)
{
    /*
     * TODO 5: Exit a read-side critical section (LOCK-FREE).
     *
     * Algorithm:
     *   atomic_store_explicit(&rcu->threads[slot].epoch, 0, memory_order_release);
     *
     * Setting epoch to 0 signals "I'm done reading, you can free old data."
     *
     * Note: Between read_lock and read_unlock, any pointer obtained
     * from a shared data structure is guaranteed to remain valid.
     * After read_unlock, those pointers may be freed at any time.
     */

    (void)slot;
}

void rcu_t::defer_free(void *ptr, rcu_free_fn free_fn)
{
    /*
     * TODO 6: Defer freeing a pointer until safe.
     *
     * Algorithm:
     *   1. Allocate a rcu_deferred_free_t node
     *   2. Set ptr, free_fn, epoch = current global_epoch
     *   3. Lock defer_lock
     *   4. Push node onto defer_lists[epoch % RCU_NUM_EPOCHS]
     *   5. Unlock
     *
     * This function is called by writers when they replace a shared
     * data structure. The old version can't be freed immediately
     * because readers may still be accessing it.
     *
     * Example use case:
     *   // Atomically replace the SSTable list after compaction
     *   old_list = atomic_exchange(&engine->sstable_list, new_list);
     *   rcu_defer_free(&engine->rcu, old_list, free_sstable_list);
     */

    (void)ptr; (void)free_fn;
}

void rcu_t::synchronize()
{
    /*
     * TODO 7: Advance the epoch and free old deferred objects.
     *
     * This is the "grace period" detection. Called periodically by
     * a background thread or by the writer after updating shared state.
     *
     * Algorithm:
     *   1. Advance global epoch:
     *        uint64_t old_epoch = atomic_fetch_add(&rcu->global_epoch, 1);
     *
     *   2. Wait for all readers to leave the old epoch:
     *        for each registered thread slot:
     *          loop:
     *            thread_epoch = atomic_load(&rcu->threads[i].epoch)
     *            if (thread_epoch == 0 || thread_epoch > old_epoch):
     *              break  // thread is not in the old epoch
     *            // Thread is still reading at the old epoch — spin/yield
     *            sched_yield() or usleep(1)
     *
     *   3. Now it's safe to free objects deferred 2+ epochs ago:
     *        free_epoch = (old_epoch - 1) % RCU_NUM_EPOCHS
     *        Lock defer_lock
     *        Walk defer_lists[free_epoch], call free_fn(ptr) for each
     *        Set defer_lists[free_epoch] = nullptr
     *        Unlock
     *
     * Why epoch - 2 (not epoch - 1):
     *   There's a race window where a reader might load the global
     *   epoch but hasn't stored it in its slot yet. Using 3 epochs
     *   (freeing at epoch-2) gives an extra epoch of safety margin.
     *
     * Performance:
     *   synchronize() is expensive (scans all threads). It should be
     *   called infrequently — e.g., after compaction installs new SSTables,
     *   not on every write.
     */

    return;
}
