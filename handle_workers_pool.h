#ifndef HANDLE_WORKERS_POOL_H
#define HANDLE_WORKERS_POOL_H

#define _GNU_SOURCE

#include <sched.h>
#include <unistd.h>

#include <sys/types.h> 
#include <sys/wait.h>

#include "handle_epoll.h"


void create_worker_pool(int server_fd, struct shm_buffer_t *shm_buffer);
void handle_worker_termination(void);

#endif