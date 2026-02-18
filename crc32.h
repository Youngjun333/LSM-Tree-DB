/**
 * crc32.h — CRC32C checksum helpers.
 */
#ifndef LSM_CRC32_H
#define LSM_CRC32_H

#include <cstddef>
#include <cstdint>

std::uint32_t lsm_crc32c_extend(std::uint32_t crc, const std::uint8_t *data, std::size_t len);
std::uint32_t lsm_crc32c(const std::uint8_t *data, std::size_t len);

#endif /* LSM_CRC32_H */
