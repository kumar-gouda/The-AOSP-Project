/**
 * @file shm_consumer.c
 * @brief Phase 1 IPC: POSIX Shared Memory Consumer
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <semaphore.h>
#include <errno.h>

#define SHM_NAME "/aosp_mastery_shm"
#define SEM_MUTEX "/aosp_sem_mutex"

struct ShmPayload {
    uint32_t sequence_id;
    char message[256];
};

int main(void) {
    printf("[Consumer] Connecting to shared memory: %s\n", SHM_NAME);

    int shm_fd = shm_open(SHM_NAME, O_RDWR, 0660);
    if (shm_fd == -1) {
        perror("shm_open failed. Ensure producer has run first");
        return 1;
    }

    struct stat st;
    if (fstat(shm_fd, &st) == -1 || st.st_size < (off_t)sizeof(struct ShmPayload)) {
        fprintf(stderr, "Shared memory object is smaller than struct ShmPayload\n");
        close(shm_fd);
        return 1;
    }

    struct ShmPayload *shm_ptr = mmap(NULL, sizeof(struct ShmPayload),
                                      PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shm_ptr == MAP_FAILED) {
        perror("mmap failed");
        close(shm_fd);
        return 1;
    }

    sem_t *sem = sem_open(SEM_MUTEX, 0);
    if (sem == SEM_FAILED) {
        perror("sem_open failed");
        munmap(shm_ptr, sizeof(struct ShmPayload));
        close(shm_fd);
        return 1;
    }

    while (sem_wait(sem) == -1) {
        if (errno != EINTR) {
            perror("sem_wait failed");
            sem_close(sem);
            munmap(shm_ptr, sizeof(struct ShmPayload));
            close(shm_fd);
            return 1;
        }
    }
    shm_ptr->message[sizeof(shm_ptr->message) - 1] = '\0';
    printf("[Consumer] Read sequence %u: '%s'\n", shm_ptr->sequence_id, shm_ptr->message);
    sem_post(sem);

    sem_close(sem);
    munmap(shm_ptr, sizeof(struct ShmPayload));
    close(shm_fd);

    // Optional: Unlink if finished
    // shm_unlink(SHM_NAME);
    // sem_unlink(SEM_MUTEX);
    return 0;
}
