#ifndef HANDLE_LOGS_H
#define HANDLE_LOGS_H


#include <time.h>
#include <stdio.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <unistd.h>


#define MAX_LOGS_PER_CONNECTION 100
#define LOG_MESSAGE_SIZE 256

static int log_id = 0;

struct connection_t {

    int client_fd;

    char client_ip[INET_ADDRSTRLEN];

    int pid;

    char logs[MAX_LOGS_PER_CONNECTION][LOG_MESSAGE_SIZE];

    size_t log_count;    
};

void collect_logs (struct connection_t* conn);

#endif
