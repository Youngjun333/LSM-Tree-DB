/**
 * direct_io.h — O_DIRECT and aligned I/O utilities.
 */
#ifndef LSM_DIRECT_IO_H
#define LSM_DIRECT_IO_H

#include <cstddef>
#include <sys/types.h>

inline constexpr std::size_t DIO_ALIGNMENT = 4096;

void *dio_alloc_aligned(std::size_t size);
void dio_free_aligned(void *ptr, std::size_t size);
int dio_open(const char *path, int flags, mode_t mode);
ssize_t dio_splice(int fd_in, off_t *off_in, int fd_out, off_t *off_out, std::size_t len);

#endif /* LSM_DIRECT_IO_H */
