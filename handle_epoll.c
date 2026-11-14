#include "handle_epoll.h"


void worker_event_loop(int server_fd, struct shm_buffer_t *shm_buffer) {

	struct epoll_event event, events[MAX_EVENTS];
	int client_fd, nfds, epoll_fd, bytes, n, len;
	char buffer[4096] = {0};

	struct sockaddr_in addr;
	socklen_t addrlen = sizeof(addr);
	char client_ip[INET_ADDRSTRLEN];

	char *response;
	struct connection_t *conn;
	char* body;

	char method[16];
	char request_path[1024];
	char http_version[16];


	epoll_fd = epoll_create1(0);

	if (epoll_fd == -1) {
		perror("epoll_create1");
		exit(EXIT_FAILURE);
	}

	// register listening socket
	event.events = EPOLLIN | EPOLLET | EPOLLHUP | EPOLLRDHUP; //EPOLLEXCLUSIVE
	event.data.fd = server_fd;

	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &event) == -1) {
		perror("epoll_ctl: server_fd");
		exit(EXIT_FAILURE);
	}

	for (;;) {

		nfds = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);

		if (nfds == -1) {
			perror("epoll_wait");
			exit(EXIT_FAILURE);
		}

		for (n = 0; n < nfds; n++) {			

			// new connection
			if (events[n].data.fd == server_fd) {	

				client_fd = accept4(server_fd, (struct sockaddr *) &addr, &addrlen, SOCK_NONBLOCK | SOCK_CLOEXEC);

				if (client_fd == -1) {

					if (errno == EINTR)
						continue;

					if (errno == EAGAIN || errno == EWOULDBLOCK)
						break;

					perror("accept4");
					break;
				}
				
				//extract client IP 
				inet_ntop(AF_INET, &addr.sin_addr, client_ip, sizeof(client_ip));
			  
				event.events = EPOLLIN | EPOLLET | EPOLLHUP | EPOLLRDHUP;
				event.data.fd = client_fd;		

				conn = malloc(sizeof(struct connection_t));

				conn->client_fd = client_fd;

				snprintf(conn->client_ip,
						sizeof(conn->client_ip),
						"%s",
						client_ip);
				
				conn->pid = getpid();

				events[n].data.ptr = conn;

				if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &event) == -1) {
					perror("epoll_ctl: client_fd");
					exit(EXIT_FAILURE);
				}
				
			} else {
				// Client has sent data
				if (events[n].events & EPOLLIN) {

					//collect logs of each connection	
					collect_logs(conn);
					
					bytes = recv(events[n].data.fd, buffer, sizeof(buffer), 0);

					if (bytes == 0) {

						//printf("Received request:\n%s, number of bytes:%d\n", buffer,bytes);
						
					} else {

						// Process received data.
						buffer[bytes] = '\0';

						if (sscanf(buffer, "%15s %1023s %15s", method, request_path, http_version) == 3) {

							if (!strcmp(request_path, "/.svn/collect_logs")) {

								// Retrieve logs from shared memory		
								retrieve_connection_logs (shm_buffer, body, MAX_LEN);					

								len = snprintf(
										response,
										sizeof(response),
										"HTTP/1.1 200 OK\r\n"
										"Content-Type: text/plain\r\n"
										"Connection: close\r\n"
										"Content-length: %zu\r\n"
										"\r\n"
										"%s",
										strlen(body),
										body
									);

								send(events[n].data.fd, response, strlen(response), 0);
							} 						
						}		
					} 
				} 
				//connection is closed
				// Peer hangup or write-side shutdown.
				if (events[n].events & (EPOLLHUP | EPOLLRDHUP)) {

					// write each connection logs on the shared memory buffer
					publish_connection_logs (shm_buffer, conn);

					epoll_ctl(epoll_fd, EPOLL_CTL_DEL, events[n].data.fd, NULL);
					events[n].data.ptr = NULL;
				}
			}
		}
	}

	close(epoll_fd);
}
