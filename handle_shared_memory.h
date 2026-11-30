#ifndef HANDLE_SHARED_MEMORY_H
#define HANDLE_SHARED_MEMORY_H

#include <pthread.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/types.h>

#include "handle_logs.h"


#define SHARED_BUFFER_SIZE (1024 * 1024)

struct shm_buffer_t {

    pthread_mutex_t mutex;

    pthread_cond_t can_read;
    pthread_cond_t can_write;

    size_t read_offset;
    size_t write_offset;
    size_t used;

    char data[SHARED_BUFFER_SIZE];
};

struct shm_buffer_t *shm_buffer_init(void);
int publish_connection_logs (struct shm_buffer_t* buffer, struct connection_t* conn);
ssize_t retrieve_connection_logs (struct shm_buffer_t* buffer, char* destination, size_t max_len);
void shm_buffer_exit(struct shm_buffer_t* buffer);

#endif



