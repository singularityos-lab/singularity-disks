#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

uint64_t sinty_disks_buffer (uint64_t size) {
    return (uint64_t) (uintptr_t) calloc (1, size > 0 ? size : 1);
}

void sinty_disks_buffer_free (uint64_t buffer) {
    free ((void *) (uintptr_t) buffer);
}

int64_t sinty_disks_copy_chunk (int32_t source, int32_t target, uint64_t address, uint64_t size, int32_t *stage, int32_t *code) {
    uint8_t *buffer = (uint8_t *) (uintptr_t) address;
    *stage = 0;
    *code = 0;
    ssize_t count;
    do count = read (source, buffer, size); while (count < 0 && errno == EINTR);
    if (count < 0) {
        *stage = 1;
        *code = errno;
        return -1;
    }
    ssize_t written = 0;
    while (written < count) {
        ssize_t step = write (target, buffer + written, count - written);
        if (step < 0) {
            if (errno == EINTR) continue;
            *stage = 2;
            *code = errno;
            return -1;
        }
        written += step;
    }
    return count;
}

int32_t sinty_disks_sync (int32_t target) {
    if (fsync (target) == 0 || errno == EINVAL) return 0;
    return errno;
}

void sinty_disks_close (int32_t descriptor) {
    close (descriptor);
}

int32_t sinty_disks_open (const char *path, int32_t reading, int32_t *code) {
    int fd = reading ? open (path, O_RDONLY) : open (path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    *code = fd < 0 ? errno : 0;
    return fd;
}

static int64_t micros (void) {
    struct timespec now;
    clock_gettime (CLOCK_MONOTONIC, &now);
    return (int64_t) now.tv_sec * 1000000 + now.tv_nsec / 1000;
}

int64_t sinty_disks_sample (int32_t descriptor, uint64_t address, uint64_t size, int64_t offset, int64_t *elapsed, int32_t *code) {
    posix_fadvise (descriptor, offset, (int64_t) size, POSIX_FADV_DONTNEED);
    int64_t start = micros ();
    ssize_t count = pread (descriptor, (void *) (uintptr_t) address, size, offset);
    *code = count < 0 ? errno : 0;
    *elapsed = micros () - start;
    return count;
}
