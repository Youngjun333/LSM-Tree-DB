/**
 * bloom.c — Bloom filter implementation.
 *
 * Assignment: Implement a bloom filter using double hashing
 * (two base hashes generate k hash functions).
 */
#include "bloom.h"
#include <stdlib.h>
#include <string.h>

/* ─── Hash Functions ──────────────────────────────────────── */

/*
 * TODO 1: Implement two independent hash functions for double hashing.
 *
 * Use MurmurHash3 or xxHash style mixing. For simplicity, you can use:
 *
 * Hash A (e.g., FNV-1a variant):
 *   uint64_t hash_a(const uint8_t *data, size_t len) {
 *       uint64_t h = 14695981039346656037ULL;  // FNV offset basis
 *       for (size_t i = 0; i < len; i++) {
 *           h ^= data[i];
 *           h *= 1099511628211ULL;  // FNV prime
 *       }
 *       return h;
 *   }
 *
 * Hash B (e.g., different seed/mixing):
 *   Use a different algorithm or seed to ensure independence.
 *
 * Double hashing formula for the i-th hash:
 *   h(i) = (hash_a + i * hash_b) % num_bits
 */

static uint64_t bloom_hash_a(const uint8_t *data, size_t len)
{
    (void)data; (void)len;
    return 0; /* TODO: implement */
}

static uint64_t bloom_hash_b(const uint8_t *data, size_t len)
{
    (void)data; (void)len;
    return 0; /* TODO: implement */
}

/* ─── Public API ──────────────────────────────────────────── */

lsm_status_t bloom_filter_t::init(size_t expected_keys, size_t bits_per_key)
{
    /*
     * TODO 2: Initialize the bloom filter.
     *
     * Requirements:
     *   - num_bits = expected_keys * bits_per_key (round up to multiple of 8)
     *   - num_hashes = (size_t)(bits_per_key * 0.693) [ln(2) optimization]
     *   - Clamp num_hashes to range [1, 30]
     *   - Allocate the bit array (calloc for zero-init)
     *   - Initialize num_keys = 0
     */

    (void)expected_keys; (void)bits_per_key;
    if (initialized_) {
        destroy();
    }
    initialized_ = false;
    return LSM_ERR_NOMEM;
}

void bloom_filter_t::destroy()
{
    /*
     * TODO 3: Free the bit array.
     */

    if (!initialized_) return;
    bits.reset();
    num_bits = 0;
    num_hashes = 0;
    num_keys = 0;
    initialized_ = false;
}

void bloom_filter_t::add(const uint8_t *key, size_t key_len)
{
    /*
     * TODO 4: Insert a key into the bloom filter.
     *
     * Algorithm:
     *   ha = bloom_hash_a(key, key_len)
     *   hb = bloom_hash_b(key, key_len)
     *   for i in [0, num_hashes):
     *     bit_pos = (ha + i * hb) % num_bits
     *     SET bit at bit_pos in bf->bits
     *   bf->num_keys++
     *
     * Bit manipulation:
     *   byte_index = bit_pos / 8
     *   bit_offset = bit_pos % 8
     *   bf->bits[byte_index] |= (1 << bit_offset)
     */

    (void)key; (void)key_len;
}

bool bloom_filter_t::may_contain(const uint8_t *key, size_t key_len) const
{
    /*
     * TODO 5: Check if a key might be in the set.
     *
     * Same hash computation as bloom_add, but TEST each bit.
     * Return false immediately if any bit is 0 (definitive negative).
     * Return true if all bits are set (possible false positive).
     */

    (void)key; (void)key_len;
    return false;
}

/* ─── Serialization ───────────────────────────────────────── */

size_t bloom_filter_t::serialized_size() const
{
    /*
     * TODO 6: Return the total serialized size.
     *
     * Format: [num_bits: 8B][num_hashes: 8B][bits: num_bits/8 bytes]
     */
    return 0;
}

lsm_status_t bloom_filter_t::serialize(uint8_t *buf, size_t buf_len) const
{
    /*
     * TODO 7: Serialize the bloom filter into buf.
     *
     * Write num_bits, num_hashes as little-endian uint64_t, then the bit array.
     * Return LSM_ERR_INVALID if buf_len is too small.
     */

    (void)buf; (void)buf_len;
    return LSM_ERR_INVALID;
}

lsm_status_t bloom_filter_t::deserialize(const uint8_t *buf, size_t buf_len)
{
    /*
     * TODO 8: Deserialize a bloom filter from buf.
     *
     * Read num_bits, num_hashes, allocate bits array, copy data.
     * Validate that buf_len matches expected size.
     */

    (void)buf; (void)buf_len;
    initialized_ = false;
    return LSM_ERR_INVALID;
}
