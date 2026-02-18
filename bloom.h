/**
 * bloom.h — Bloom filter APIs.
 */
#ifndef LSM_BLOOM_H
#define LSM_BLOOM_H

#include "common.h"

#include <cstddef>
#include <cstdint>
#include <memory>

class bloom_filter_t {
public:
    bloom_filter_t() = default;
    bloom_filter_t(std::size_t expected_keys_in, std::size_t bits_per_key_in) {
        (void)init(expected_keys_in, bits_per_key_in);
    }
    ~bloom_filter_t() { destroy(); }

    bloom_filter_t(const bloom_filter_t &) = delete;
    bloom_filter_t &operator=(const bloom_filter_t &) = delete;
    bloom_filter_t(bloom_filter_t &&) = delete;
    bloom_filter_t &operator=(bloom_filter_t &&) = delete;

    std::unique_ptr<std::uint8_t[]> bits{};
    std::size_t num_bits{0};
    std::size_t num_hashes{0};
    std::size_t num_keys{0};

    lsm_status_t init(std::size_t expected_keys, std::size_t bits_per_key);
    void destroy();
    void add(const std::uint8_t *key, std::size_t key_len);
    bool may_contain(const std::uint8_t *key, std::size_t key_len) const;
    std::size_t serialized_size() const;
    lsm_status_t serialize(std::uint8_t *buf, std::size_t buf_len) const;
    lsm_status_t deserialize(const std::uint8_t *buf, std::size_t buf_len);
    bool is_initialized() const { return initialized_; }

private:
    bool initialized_{false};
};

#endif /* LSM_BLOOM_H */
