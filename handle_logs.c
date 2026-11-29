#include "handle_logs.h"


void collect_logs (struct connection_t* conn) {

    /*printf("**** client_ip-1: %s ****\n", conn->client_ip);
    printf("**** client_fd-1: %d ****\n", conn->client_fd);
    printf("**** pid-1: %d ****\n", conn->pid);
    printf("**** log_count-1: %d ****\n", conn->log_count);
    printf("**** logs-1: %s ****\n", conn->logs[conn->log_count]);*/


    if (conn->log_count >= MAX_LOGS_PER_CONNECTION)
        return;

    //log message -> <timestamp><client_ip><pid>    
    char message[LOG_MESSAGE_SIZE];

    snprintf(
        message, 
        sizeof(message),
        "%ld %s %d\r\n",
        (long)time(NULL),
        conn->client_ip,
        conn->pid);   

    snprintf(
        conn->logs[conn->log_count],
        LOG_MESSAGE_SIZE,
        "%s",
        message
    );

    //printf("**** logs-1: %s ****\n", conn->logs[conn->log_count]);
    
    conn->log_count = ++log_id;
}