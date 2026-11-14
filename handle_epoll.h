#ifndef HANDLE_EPOLL_H
#define HANDLE_EPOLL_H

#define _GNU_SOURCE

#include <errno.h>
#include <stdlib.h>

#include <sys/socket.h>
#include <sys/epoll.h>

#include "handle_shared_memory.h"


#define MAX_EVENTS 1024
#define MAX_LEN 1024

void worker_event_loop(int server_fd, struct shm_buffer_t *shm_buffer);

#endif