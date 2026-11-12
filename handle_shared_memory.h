int n = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);

for (int i = 0; i < n; i++) {

    connection_t *conn = events[i].data.ptr;

    uint32_t flags = events[i].events;

    if (flags & EPOLLERR) {

        // Socket error.
        close_connection(epoll_fd, conn, shared_logs);
        continue;
    }

    if (flags & EPOLLIN) {

        int bytes = recv(
            conn->client_fd,
            buffer,
            sizeof(buffer),
            0
        );

        if (bytes > 0) {
            // Process received data.
        }
        else if (bytes == 0) {
            // Peer performed orderly shutdown.
            close_connection(epoll_fd, conn, shared_logs);
            continue;
        }
        else if (errno == EAGAIN || errno == EWOULDBLOCK) {
            // No more data currently available.
        }
        else if (errno == EINTR) {
            // Retry recv().
        }
        else {
            // Socket failure.
            close_connection(epoll_fd, conn, shared_logs);
            continue;
        }
    }

    if (flags & (EPOLLHUP | EPOLLRDHUP)) {
        // Peer hangup or write-side shutdown.
        // Process any remaining readable data first.
        close_connection(epoll_fd, conn, shared_logs);
        continue;
    }
}

void close_connection(
    int epoll_fd,
    connection_t *conn,
    shared_log_buffer_t *shared)
{
    if (!conn || conn->closing)
        return;

    conn->closing = 1;

    add_connection_event(conn, "Connection terminated");

    conn->closed_at = time(NULL);

    publish_connection_log(shared, conn);

    epoll_ctl(
        epoll_fd,
        EPOLL_CTL_DEL,
        conn->client_fd,
        NULL
    );

    close(conn->client_fd);

    free(conn);
}