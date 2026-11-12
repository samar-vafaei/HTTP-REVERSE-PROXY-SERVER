#include <pthread.h>

typedef struct {
    completed_connection_t records[MAX_COMPLETED_CONNECTIONS];

    size_t head;
    size_t count;

    pthread_mutex_t mutex;

} shared_log_buffer_t;



shared_log_buffer_t *shared_logs = mmap(
    NULL,
    sizeof(*shared_logs),
    PROT_READ | PROT_WRITE,
    MAP_SHARED | MAP_ANONYMOUS,
    -1,
    0
);

if (shared_logs == MAP_FAILED) {
    perror("mmap");
    exit(EXIT_FAILURE);
}

memset(shared_logs, 0, sizeof(*shared_logs));

pthread_mutexattr_t attr;

pthread_mutexattr_init(&attr);

pthread_mutexattr_setpshared(
    &attr,
    PTHREAD_PROCESS_SHARED
);

pthread_mutex_init(&shared_logs->mutex, &attr);

pthread_mutexattr_destroy(&attr);

void publish_connection_log(
    shared_log_buffer_t *shared,
    connection_t *conn)
{
    pthread_mutex_lock(&shared->mutex);

    completed_connection_t *record =
        &shared->records[shared->head];

    record->connection_id = conn->connection_id;
    record->worker_pid = conn->worker_pid;

    snprintf(
        record->client_ip,
        sizeof(record->client_ip),
        "%s",
        conn->client_ip
    );

    record->accepted_at = conn->accepted_at;
    record->closed_at = conn->closed_at;

    record->event_count = conn->event_count;

    memcpy(
        record->events,
        conn->events,
        conn->event_count * sizeof(connection_event_t)
    );

    shared->head =
        (shared->head + 1) % MAX_COMPLETED_CONNECTIONS;

    if (shared->count < MAX_COMPLETED_CONNECTIONS) {
        shared->count++;
    }

    pthread_mutex_unlock(&shared->mutex);
}

void retrieve_connection_logs(
    shared_log_buffer_t *shared,
    int client_fd)
{
    completed_connection_t *snapshot =
        malloc(sizeof(shared->records));

    if (snapshot == NULL)
        return;

    pthread_mutex_lock(&shared->mutex);

    size_t count = shared->count;

    size_t oldest =
        (shared->head + MAX_COMPLETED_CONNECTIONS - count)
        % MAX_COMPLETED_CONNECTIONS;

    for (size_t i = 0; i < count; i++) {
        size_t index =
            (oldest + i) % MAX_COMPLETED_CONNECTIONS;

        snapshot[i] = shared->records[index];
    }

    pthread_mutex_unlock(&shared->mutex);

    // Format snapshot as JSON or text.
    // Send the HTTP response using client_fd.

    free(snapshot);
}

