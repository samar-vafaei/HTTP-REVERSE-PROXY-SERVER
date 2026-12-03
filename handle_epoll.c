#include "handle_epoll.h"


void worker_event_loop(int server_fd, struct shm_buffer_t *shm_buffer) {

	struct epoll_event event, events[MAX_EVENTS];
	int client_fd, nfds, epoll_fd, n, len;
	char buffer[4096] = {0};

	struct sockaddr_in addr;
	socklen_t addrlen = sizeof(addr);
	char client_ip[INET_ADDRSTRLEN];

	struct connection_t *conn;
	
	char *RESPONSE;
	char response[8192] = {0};		
	char body[1024] = {0};

	char method[16];
	char request_path[1024];
	char http_version[16];

	size_t nBYTES, response_len;
	ssize_t bytes;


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

			if (errno == EINTR)
				continue;

			perror("epoll_wait");
			exit(EXIT_FAILURE);
		}

		for (n = 0; n < nfds; n++) {			

			// TCP connection
			if (events[n].data.fd == server_fd) {	

				while(1) {

					client_fd = accept4(server_fd, (struct sockaddr *) &addr, &addrlen, SOCK_NONBLOCK | SOCK_CLOEXEC);

					if (client_fd == -1) {

						if (errno == EINTR)
							continue;

						if (errno == EAGAIN || errno == EWOULDBLOCK)
							break;

						perror("accept4");
						break;
					}
				
					// extract client IP 
					inet_ntop(AF_INET, &addr.sin_addr, client_ip, sizeof(client_ip));
			  
					// add client_fd in an epoll interest list
					event.events = EPOLLIN | EPOLLET | EPOLLHUP | EPOLLRDHUP;
					event.data.fd = client_fd;

					conn = malloc(sizeof(struct connection_t));

					if (conn == NULL) {

						perror("malloc");
						close(client_fd);
						continue;
					}

					conn->client_fd = client_fd;

					snprintf(conn->client_ip,
							sizeof(conn->client_ip),
							"%s",
							client_ip);
				
					conn->pid = getpid();

					conn->log_count = 0;

					event.data.ptr = conn;

					if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &event) == -1) {

						perror("epoll_ctl: client_fd");

						close(client_fd);
						free(conn);

						exit(EXIT_FAILURE);
					}
				}
				
			} else {
				// HTTP request over established TCP connection
				if (events[n].events & EPOLLIN) {

					conn = event.data.ptr;
					
					while (1) {

						bytes = recv(conn->client_fd, buffer, sizeof(buffer)-1, 0);

						if (bytes > 0) {
							// Process received data					
							buffer[bytes] = '\0';

							if (sscanf(buffer, "%15s %1023s %15s", method, request_path, http_version) == 3) {							

								printf("Method: %s ... %s ... %s\n\n", method, request_path, http_version);

								// handle curl request
								if (!strcmp(request_path, "/.svn/collect_logs")) {

									// Retrieve logs from shared memory		
									nBYTES = retrieve_connection_logs (shm_buffer, body, MAX_LEN);
									printf("read-buffer: %zu\n",nBYTES);

									if(nBYTES == 0){

										printf("*********************\n");

										RESPONSE =							
										"HTTP/1.1 200 OK\r\n"
										"Content-Type: text/plain\r\n"									
										"Connection: close\r\n"
										"Content-Length: 0\r\n"
										"\r\n";									
									
										printf("**** RESPONSE: %s ****\n",RESPONSE);

										printf("Number of bytes sent: %d\n",send(conn->client_fd, RESPONSE, strlen(RESPONSE), 0));	
									}
													
									printf("========== SHARED BUFFER ==========\n");

									fwrite(body, 1, nBYTES, stdout);

									printf("\n===================================\n");
									
									len = snprintf(
											response,
											sizeof(response),
											"HTTP/1.1 200 OK\r\n"
											"Content-Type: text/plain\r\n"
											"Connection: close\r\n"
											"Content-length: %zu\r\n"
											"\r\n",										
											nBYTES										
										);

									memcpy(response + len, body, nBYTES);

									response_len = (size_t)len + nBYTES;

									printf("========== SHARED BUFFER ==========\n");

									fwrite(response, 1, response_len, stdout);

									printf("\n===================================\n");

									printf("Number of bytes sent: %d\n",send(conn->client_fd, response, response_len, 0));
								} else {
									// handle other incoming HTTP request
									// collect logs of each connection	
									collect_logs(conn);															
								}
							}				 
						}

						if (bytes == 0) {
							// Client disconnected
							break;
						}

						if (errno == EAGAIN || errno == EWOULDBLOCK) {
							// All currently available data has been read
							break;
						}

						if (errno == EINTR) {
							continue;
						}

						// Handle other errors
						break;
					}									
				} 
				// connection is closed
				// Peer hangup or write-side shutdown.
				if (events[n].events & (EPOLLHUP | EPOLLRDHUP)) {

					conn = event.data.ptr;

					// write each connection logs on the shared memory buffer					
					publish_connection_logs (shm_buffer, conn);					
					
					epoll_ctl(epoll_fd, EPOLL_CTL_DEL, conn->client_fd, NULL);					
					close(conn->client_fd);
					free(conn);
				}
			}
		}
	}

	close(epoll_fd);
}
