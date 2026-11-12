#include "handle_logs.h"


void collect_logs (struct connection_t* conn) {

    if (conn->log_count >= MAX_LOGS_PER_CONNECTION) {

        //void publish_connection_log(shared_log_buffer_t *shared, connection_t *conn);
        //log_id = 0;
        //conn->log_count = log_id;
        //conn->logs[conn->log_count]={0};
        return;
    }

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

    conn->log_count = ++log_id;
}