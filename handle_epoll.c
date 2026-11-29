#include "handle_epoll.h"


void worker_event_loop(int server_fd, struct shm_buffer_t *shm_buffer) {

	struct epoll_event event, events[MAX_EVENTS];
	int client_fd, nfds, epoll_fd, bytes, n, len;
	char buffer[4096] = {0};

	struct sockaddr_in addr;
	socklen_t addrlen = sizeof(addr);
	char client_ip[INET_ADDRSTRLEN];

	char *RESPONSE;
	char response[8192] = {0};
	struct connection_t *conn;
	//char* body;
	char body[1024] = {0};

	char method[16];
	char request_path[1024];
	char http_version[16];

	size_t nBYTES, response_len;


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
				
				// extract client IP 
				inet_ntop(AF_INET, &addr.sin_addr, client_ip, sizeof(client_ip));
			  
				// add client_fd in an epoll interest list
				event.events = EPOLLIN | EPOLLET | EPOLLHUP | EPOLLRDHUP;
				event.data.fd = client_fd;		

				conn = malloc(sizeof(struct connection_t));

				conn->client_fd = client_fd;

				snprintf(conn->client_ip,
						sizeof(conn->client_ip),
						"%s",
						client_ip);
				
				conn->pid = getpid();

				conn->log_count = 0;

				//events[n].data.ptr = conn;
				event.data.ptr = conn;

				if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &event) == -1) {
					perror("epoll_ctl: client_fd");
					exit(EXIT_FAILURE);
				}
				
			} else {
				// established connection
				// client has sent data
				if (events[n].events & EPOLLIN) {

					//collect logs of each connection	
					//collect_logs(conn);
					
				    struct connection_t* test = event.data.ptr;
					/*printf("**** client_ip-2: %s ****\n", conn->client_ip);
					printf("**** client_fd-2: %d ****\n", conn->client_fd);
					printf("**** pid-2: %d ****\n", conn->pid);
					printf("**** log_count-2: %d ****\n", conn->log_count);
					printf("**** logs-2: %s ****\n", conn->logs[conn->log_count]);*/
					
					bytes = recv(test->client_fd, buffer, sizeof(buffer)-1, 0);

					// if(bytes == -1){
					// 	printf("*** HELLO SAMAR+++ fd: %d ... %d ****\n",events[n].data.fd,event.data.fd);
					// 	perror("recv: recv method");
					// 	exit(EXIT_FAILURE);
					// }

					if (bytes == 0) {

						// printf("Received request:\n%s, number of bytes:%d\n", buffer,bytes);														
						
					} else {

						// Process received data.						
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

									printf("Number of bytes sent: %d\n",send(test->client_fd, RESPONSE, strlen(RESPONSE), 0));	
								}
								
								printf("========== SHARED BUFFER ==========\n");

								fwrite(body, 1, nBYTES, stdout);

								printf("\n===================================\n");
								
								//printf("**** response: %s ****\n",body);
								//body[MAX_LEN] = '\0';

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

								//printf("**** response: %s %d ****\n",response, len);
								//send(events[n].data.fd, response, strlen(response), 0);
								printf("Number of bytes sent: %d\n",send(test->client_fd, response, response_len, 0));
							} else {
								// handle other incoming HTTP request
								collect_logs(event.data.ptr);															
							}
						}	
					} 
				} 
				// connection is closed
				// Peer hangup or write-side shutdown.
				if (events[n].events & (EPOLLHUP | EPOLLRDHUP)) {

					struct connection_t* test = event.data.ptr;
					printf("**** HELLO SAMAR %d ****\n",test->client_fd);

					// write each connection logs on the shared memory buffer
					//publish_connection_logs (shm_buffer, conn);
					publish_connection_logs (shm_buffer, event.data.ptr);
					//printf("conn_logs:%s",conn->logs[10][256]);

					
					free(conn);
					close(client_fd);
					epoll_ctl(epoll_fd, EPOLL_CTL_DEL, test->client_fd, NULL);
					//events[n].data.ptr = NULL;
					//free(conn);
				}
			}
		}
	}

	close(epoll_fd);
}
