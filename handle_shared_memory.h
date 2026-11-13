#ifndef HANDLE_LOGS_H
#define HANDLE_LOGS_H

#include <pthread.h>
#include "handle_logs.h"

typedef struct {
    completed_connection_t records[MAX_COMPLETED_CONNECTIONS];

    size_t head;
    size_t count;

    pthread_mutex_t mutex;

} shared_log_buffer_t;



