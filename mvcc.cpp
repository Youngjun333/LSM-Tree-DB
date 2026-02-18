/**
 * mvcc.c — Multi-Version Concurrency Control implementation.
 *
 * Assignment: Implement MVCC with snapshot isolation and active
 * snapshot tracking for garbage collection.
 */
#include "mvcc.h"
#include <string.h>

lsm_status_t mvcc_t::init()
{
    /*
     * TODO 1: Initialize the MVCC subsystem.
     *
     * Requirements:
     *   - atomic_init(&m->next_seq, 1) — sequence 0 is reserved
     *   - atomic_init(&m->next_txn_id, 1)
     *   - Initialize snapshot_count = 0
     *   - Initialize the rwlock: pthread_rwlock_init(&m->snapshot_lock, nullptr)
     *   - Zero the active_snapshots array
     */

    if (initialized_) {
        destroy();
    }
    initialized_ = false;
    return LSM_ERR_NOMEM;
}

void mvcc_t::destroy()
{
    if (!initialized_) return;
    pthread_rwlock_destroy(&snapshot_lock);
    initialized_ = false;
}

lsm_status_t mvcc_t::begin(lsm_txn_t *txn, bool read_only)
{
    /*
     * TODO 2: Begin a new transaction.
     *
     * Algorithm:
     *   1. Assign a unique txn_id: atomic_fetch_add(&m->next_txn_id, 1)
     *   2. Capture the current sequence as the read snapshot:
     *      txn->read_seq = atomic_load(&m->next_seq) - 1
     *      (The snapshot sees everything committed before this point)
     *   3. Register the snapshot in active_snapshots:
     *      - Write-lock the snapshot_lock
     *      - Insert txn->read_seq into the sorted array
     *      - Increment snapshot_count
     *      - Unlock
     *   4. Set txn->read_only, txn->committed = false
     *
     * Why track active snapshots:
     *   During compaction, we must not discard any version that is
     *   still visible to an active transaction. The oldest active
     *   snapshot determines the cutoff for GC.
     *
     * Optimization note:
     *   Using a rwlock for the snapshot list is acceptable because
     *   snapshot registration/release is infrequent compared to
     *   read/write operations. The hot path (reads) never touches this.
     */

    (void)txn; (void)read_only;
    return LSM_ERR_NOMEM;
}

uint64_t mvcc_t::alloc_seq()
{
    /*
     * TODO 3: Allocate the next write sequence number.
     *
     * Simply: return atomic_fetch_add(&m->next_seq, 1);
     *
     * Each write operation (put/delete) gets a unique, monotonically
     * increasing sequence number. This is the "version" of that write.
     */

    return 0;
}

lsm_status_t mvcc_t::commit(lsm_txn_t *txn)
{
    /*
     * TODO 4: Commit a transaction.
     *
     * Algorithm:
     *   1. For write transactions:
     *      - Assign write_seq = mvcc_alloc_seq(m)
     *      - (In a full implementation, you'd check for write conflicts
     *        here — e.g., if another transaction modified the same keys
     *        since our read_seq. For this assignment, assume no conflicts.)
     *   2. Remove our snapshot from active_snapshots:
     *      - Write-lock snapshot_lock
     *      - Find and remove txn->read_seq from the sorted array
     *        (shift remaining elements left)
     *      - Decrement snapshot_count
     *      - Unlock
     *   3. Set txn->committed = true
     *
     * Conflict detection (BONUS):
     *   To implement serializable snapshot isolation (SSI):
     *   - Track the read set (keys read during the transaction)
     *   - Track the write set (keys written)
     *   - At commit time, check if any key in our read set was
     *     modified by another transaction that committed after our
     *     read_seq but before now
     *   - If so, abort with LSM_ERR_TXN_CONFLICT
     */

    (void)txn;
    return LSM_OK;
}

lsm_status_t mvcc_t::abort(lsm_txn_t *txn)
{
    /*
     * TODO 5: Abort a transaction.
     *
     * Same as commit for snapshot cleanup, but don't assign write_seq
     * and discard any buffered writes (if you implemented write buffering).
     *
     * Remove snapshot from active_snapshots the same way as commit.
     */

    (void)txn;
    return LSM_OK;
}

uint64_t mvcc_t::oldest_snapshot() const
{
    /*
     * TODO 6: Return the oldest active snapshot sequence number.
     *
     * Algorithm:
     *   - Read-lock snapshot_lock
     *   - If snapshot_count == 0: return next_seq (nothing is pinned)
     *   - Else: return active_snapshots[0] (array is sorted)
     *   - Unlock
     *
     * Compaction uses this to determine which old versions can be
     * safely discarded. Any version with seq >= oldest_snapshot
     * must be kept because some transaction might still read it.
     */

    return 0;
}
