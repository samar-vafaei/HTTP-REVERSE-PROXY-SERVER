#include "handle_shared_memory.h"


struct shm_buffer_t* shm_buffer_init(void) {
    
    struct shm_buffer_t *buffer = mmap(NULL, sizeof(struct shm_buffer_t), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    if (buffer == MAP_FAILED) {
        perror("mmap");
        return NULL;
    }

    pthread_mutexattr_t mutex_attr;
    pthread_condattr_t cond_attr;

    if (pthread_mutexattr_init(&mutex_attr) != 0) {
        munmap(buffer, sizeof(*buffer));
        return NULL;
    }

    if (pthread_mutexattr_setpshared(&mutex_attr, PTHREAD_PROCESS_SHARED) != 0) {
        pthread_mutexattr_destroy(&mutex_attr);
        return NULL;
    }

    if (pthread_condattr_init(&cond_attr) != 0) {
        pthread_mutexattr_destroy(&mutex_attr);
        return NULL;
    }

    if (pthread_condattr_setpshared(&cond_attr, PTHREAD_PROCESS_SHARED) != 0) {
        pthread_condattr_destroy(&cond_attr);
        return NULL;
    }

    if (pthread_mutex_init(&buffer->mutex, &mutex_attr) != 0) {
        pthread_condattr_destroy(&cond_attr);
        return NULL;
    }

    if (pthread_cond_init(&buffer->can_read, &cond_attr) != 0) {
        pthread_mutex_destroy(&buffer->mutex);
        return NULL;
    }

    if (pthread_cond_init(&buffer->can_write, &cond_attr) != 0) {
        pthread_cond_destroy(&buffer->can_read);
        return NULL;
    }

    pthread_mutexattr_destroy(&mutex_attr);
    pthread_condattr_destroy(&cond_attr);

    return buffer;   
}

// write on shared memory buffer
int publish_connection_logs (struct shm_buffer_t* buffer, struct connection_t* conn) {

    if (conn->log_count == 0)
        return -1;

    size_t total_bytes = 0;
    for (size_t i = 0; i < conn->log_count; i++) {
        total_bytes += strlen(conn->logs[i]);
    }

    if (total_bytes > SHARED_BUFFER_SIZE)
        return -1;

    pthread_mutex_lock(&buffer->mutex);

    // free space
    while (SHARED_BUFFER_SIZE - buffer->used < total_bytes) {
        pthread_cond_wait(&buffer->can_write, &buffer->mutex);
    }

    size_t free = SHARED_BUFFER_SIZE - buffer->write_offset;    

    if (free > total_bytes)
        free = total_bytes;

    memcpy(buffer->data + buffer->write_offset, conn->logs, free);
    
    // circular-buffer mechanism -- rewrite the used part of shared memory
    memcpy(buffer->data, conn->logs + free, total_bytes - free);

    buffer->write_offset = (buffer->write_offset + total_bytes) % SHARED_BUFFER_SIZE;

    buffer->used += total_bytes;

    printf("========== SOURCE LOGS ==========\n");

    fwrite(conn->logs, 1, total_bytes, stdout);

    printf("\nLog count: %zu\n", total_bytes);

     // DEBUG: Print shared buffer content
    printf("========== SHARED BUFFER ==========\n");

    fwrite(buffer->data, 1, buffer->used, stdout);

    printf("\n===================================\n");

    printf("Write offset: %zu\n", buffer->write_offset);
    printf("Used bytes: %zu\n", buffer->used);


    pthread_cond_signal(&buffer->can_read);

    pthread_mutex_unlock(&buffer->mutex);

    return 0;
}

// read from shared memory buffer
ssize_t retrieve_connection_logs (struct shm_buffer_t* buffer, char* destination, size_t max_len) {

    pthread_mutex_lock(&buffer->mutex);

    while (buffer->used == 0) {
        pthread_cond_wait(&buffer->can_read, &buffer->mutex);
    }

    // if(buffer->used == 0){
    //     return 0;
    // }

    size_t len = buffer->used;

    if (len > max_len)
        len = max_len;

    size_t first = SHARED_BUFFER_SIZE - buffer->read_offset;

    if (first > len)
        first = len;

    memcpy(destination,buffer->data + buffer->read_offset,first);

    memcpy(destination + first, buffer->data, len - first);

    buffer->read_offset = (buffer->read_offset + len) % SHARED_BUFFER_SIZE;

    buffer->used -= len;

    pthread_cond_broadcast(&buffer->can_write);

    pthread_mutex_unlock(&buffer->mutex);

    return (ssize_t)len;
}

// release shared memory buffer
void shm_buffer_exit(struct shm_buffer_t* buffer){

    if (munmap(buffer, sizeof(struct shm_buffer_t)) == -1) {
        perror("munmap");
    }
}

    

    

   

    


