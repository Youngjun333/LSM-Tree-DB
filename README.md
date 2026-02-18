# High-Performance LSM-Tree Storage Engine

## Programming Assignment: Build a Production-Grade Key-Value Store in C

### Architecture Overview

```
┌─────────────────────────────────────────────────────────────┐
│                      Client API                              │
│                  put() / get() / delete() / scan()           │
├─────────────────────────────────────────────────────────────┤
│                  MVCC Transaction Layer                       │
│         begin_txn() / commit() / abort() / snapshot()        │
├──────────────┬──────────────────────────────────────────────┤
│     WAL      │            Memtable (Active)                  │
│  (io_uring)  │     Lock-Free Skip List or Concurrent HT     │
│              ├──────────────────────────────────────────────┤
│              │         Memtable (Immutable, flushing)        │
├──────────────┴──────────────────────────────────────────────┤
│                    SSTable Manager                            │
│              Level 0  ──  Level 1  ── ... ── Level N         │
│        (Sorted String Tables with bloom filters + index)     │
├─────────────────────────────────────────────────────────────┤
│                  Compaction Engine                            │
│         splice()/Direct I/O zero-copy merge-sort             │
├─────────────────────────────────────────────────────────────┤
│                  I/O Subsystem                                │
│            io_uring async ring + page cache mgmt             │
├─────────────────────────────────────────────────────────────┤
│           Custom Allocator / Memory-Mapped Files             │
│         Arena + Slab + mmap with huge page support           │
└─────────────────────────────────────────────────────────────┘
```

### Build Order (Recommended)

Complete the modules in this order — each builds on the previous:

1. **Phase 1: Foundation**
   - `src/alloc/arena.c`       — Arena allocator
   - `src/alloc/slab.c`        — Slab allocator for fixed-size objects
   - `src/util/bloom.c`        — Bloom filter
   - `src/util/crc32.c`        — Checksums

2. **Phase 2: I/O Subsystem**
   - `src/io/uring.c`          — io_uring wrapper
   - `src/io/direct_io.c`      — O_DIRECT aligned I/O
   - `src/io/mmap_file.c`      — Memory-mapped file management

3. **Phase 3: Write Path**
   - `src/memtable/skiplist.c`  — Lock-free skip list
   - `src/wal/wal.c`           — Write-ahead log
   - `src/core/engine.c`       — Top-level put/get wiring

4. **Phase 4: Read Path / Persistence**
   - `src/sstable/writer.c`    — SSTable file writer
   - `src/sstable/reader.c`    — SSTable file reader
   - `src/sstable/index.c`     — Sparse index + block index

5. **Phase 5: Background Work**
   - `src/compaction/compaction.c` — Tiered/leveled compaction
   - `src/compaction/merge.c`     — K-way merge iterator

6. **Phase 6: Transactions**
   - `src/mvcc/mvcc.c`         — Multi-version concurrency control
   - `src/mvcc/rcu.c`          — Read-Copy-Update for snapshots

### Building

```bash
make          # build everything
make test     # run unit tests
make bench    # run benchmarks
```

### Key Design Constraints

- C11 with `_Atomic` (no external concurrency libraries)
- Linux 5.10+ required (io_uring)
- O_DIRECT with 4K-aligned buffers
- Lock-free on the read path
- All allocations through custom allocators (no raw malloc in hot paths)
