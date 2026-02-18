/**
 * crc32.c — CRC32C implementation.
 *
 * Assignment: Implement CRC32C using a lookup table, with optional
 * hardware acceleration via __builtin_ia32_crc32 intrinsics.
 */
#include "crc32.h"

/*
 * TODO 1: Generate the CRC32C lookup table.
 *
 * The CRC32C polynomial is 0x82F63B78 (Castagnoli).
 *
 * Build a 256-entry table at compile time or at first use:
 *   for i in [0, 256):
 *     crc = i
 *     for j in [0, 8):
 *       if crc & 1:
 *         crc = (crc >> 1) ^ 0x82F63B78
 *       else:
 *         crc = crc >> 1
 *     table[i] = crc
 */
static uint32_t crc32c_table[256];
static bool     crc32c_table_init = false;

static void init_table(void)
{
    /* TODO: Fill crc32c_table using the algorithm above */
    /* Set crc32c_table_init = true when done */
    (void)crc32c_table;
    crc32c_table_init = true;
}

uint32_t lsm_crc32c_extend(uint32_t crc, const uint8_t *data, size_t len)
{
    /*
     * TODO 2: Compute CRC32C.
     *
     * Software path:
     *   if (!crc32c_table_init) init_table();
     *   crc = ~crc;
     *   for each byte b in data:
     *     crc = crc32c_table[(crc ^ b) & 0xFF] ^ (crc >> 8)
     *   return ~crc
     *
     * BONUS: Hardware acceleration path:
     *   #ifdef __SSE4_2__
     *   Use __builtin_ia32_crc32qi (byte), __builtin_ia32_crc32di (8-byte)
     *   Process 8 bytes at a time, then handle remainder byte-by-byte.
     *   #endif
     */

    (void)crc; (void)data; (void)len;
    return 0;
}

uint32_t lsm_crc32c(const uint8_t *data, size_t len)
{
    return lsm_crc32c_extend(0, data, len);
}
