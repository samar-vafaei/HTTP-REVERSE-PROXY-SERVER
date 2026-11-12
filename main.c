#define _GNU_SOURCE

#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <fcntl.h>
//#include <time.h>
#include <sched.h>

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <sys/wait.h>

#include "handle_logs.h"


#define PORT 8080
#define MAX_EVENTS 1024

#define MAX_LOGS_PER_CONNECTION 100
#define LOG_MESSAGE_SIZE 256


static void worker_event_loop(int server_fd){

	struct epoll_event event, events[MAX_EVENTS];
	int client_fd, nfds, epoll_fd, bytes, n;
	char buffer[4096] = {0};

	struct sockaddr_in addr;
	socklen_t addrlen = sizeof(addr);
	char client_ip[INET_ADDRSTRLEN];

	char *response;
	struct connection_t *conn;

	char logs[MAX_LOGS_PER_CONNECTION][LOG_MESSAGE_SIZE]={};
    size_t log_count=0;    


	epoll_fd = epoll_create1(0);

	if (epoll_fd == -1) {
		perror("epoll_create1");
		exit(EXIT_FAILURE);
	}

	// register listening ssocket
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
					//exit(EXIT_FAILURE);
					break;
				}
				
				//extract client IP 
				inet_ntop(AF_INET, &addr.sin_addr, client_ip, sizeof(client_ip));
			  
				event.events = EPOLLIN | EPOLLET | EPOLLHUP | EPOLLRDHUP;
				event.data.fd = client_fd;		

				conn = calloc(1, sizeof(struct connection_t));

				conn->client_fd = client_fd;
				//conn->request_timestamp = (long)time(NULL);

				snprintf(conn->client_ip,
						sizeof(conn->client_ip),
						"%s",
						client_ip);
				
				conn->pid = getpid();
				//event.data.ptr = conn;
				events[n].data.ptr = conn;
				
				
				printf("**** conn->client_fd %d %d %d\n", event.data.fd,((struct connection_t *) events[n].data.ptr)->client_fd,conn->client_fd);
				// ((struct connection_t *) event.data.ptr)->request_timestamp = (long)time(NULL);
				
				

				if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &event) == -1) {
					perror("epoll_ctl: client_fd");
					exit(EXIT_FAILURE);
				}
				
			} else {
				//events[n].data.fd --> new client connection fd
				if (events[n].events & EPOLLIN) {

					//collect logs	
					//if(conn->client_fd != -1)			
					//collect_logs((struct connection_t *) events[n].data.ptr);
					
						//printf("**** conn->client_fd %d %s %ld\n",events[n].data.fd, event.data.fd,((struct connection_t *) event.data.ptr)->request_timestamp);


					// Client has sent data
					bytes = recv(events[n].data.fd, buffer, sizeof(buffer), 0);
					
					if (bytes == 0) {

						printf("Received request:\n%s, number of bytes:%d\n", buffer,bytes);

					} else {

						printf("*** Worker PID %d accepted client FD %d. ***\n", getpid(), client_fd);

						// Process client data here
						buffer[bytes] = '\0';

						char method[16];
						char request_path[1024];
						char http_version[16];

						if (sscanf(buffer, "%15s %1023s %15s", method, request_path, http_version) == 3) {

							printf("Method: %s\n", method);
							printf("Path: %s\n", request_path);
							printf("HTTP Version: %s\n", http_version);

							if (!strcmp(request_path, "/.svn/collect_logs")) {

								// Retrieve logs							
								response =
									"HTTP/1.1 200 OK\r\n"
									"Content-Type: text/plain\r\n"
									"Content-Length: 12\r\n"
									"Connection: close\r\n"
									"\r\n"
									"Hello World!";

								//const char *body = events[n].data.ptr;
								//struct log_msg* test = events[n].data.ptr;
								//printf("*** COLLECT-LOGS ... %ld %s %d ***\n", test->timestamp, test->client_ip, test->pid);
								// const char *body = "Hello from epoll worker!\n";

								/*char response[1024];
								int len = snprintf(
									response,
									sizeof(response),
									"HTTP/1.1 200 OK\r\n"
									"Content-Type: text/plain\r\n"
									"Connection: close\r\n"
									"Content-Length: %zu\r\n"
									"\r\n"
									"%s",
									strlen(body),
									body
								);*/

								send(events[n].data.fd, response, strlen(response), 0);
							} 						
						}							
					}
				} else if (events[n].events & (EPOLLHUP | EPOLLRDHUP)) {
					//connection is closed
					//events[n].data.ptr = NULL 
					// Peer hangup or write-side shutdown.

					//connection close
					//void publish_connection_log(shared_log_buffer_t *shared, connection_t *conn);

					// Process any remaining readable data first.
					//close_connection(epoll_fd, conn, shared_logs);
					//epoll_ctl(epoll_fd, EPOLL_CTL_DEL, events[n].data.fd, NULL);

					//close(events[n].data.fd);
					//close(conn->client_fd);

					//free(conn);
				}
			}
		}
	}

	close(epoll_fd);
}

static void create_worker_pool(int server_fd){

	pid_t pid;

	cpu_set_t cpuset;
	CPU_ZERO(&cpuset);

	if(sched_getaffinity(0, sizeof(cpuset), &cpuset) == -1){
		perror("sched_getaffinity");
		exit(EXIT_FAILURE);
	}

	int cpu_ids[CPU_SETSIZE];
	int cpu_count = 0;

	// number of available CPU = number of workers
	for (int cpu = 0; cpu < CPU_SETSIZE; cpu++) {

		if (CPU_ISSET(cpu, &cpuset)) {
			cpu_ids[cpu_count++] = cpu;
		}
	}

	printf("Available CPUs: %d\n", cpu_count);

	for(int i=0; i<cpu_count; i++){

		pid = fork();

		switch (pid) {
		   case -1:
		       perror("fork");
		       exit(EXIT_FAILURE);
		   case 0:
		       CPU_ZERO(&cpuset);
		       CPU_SET(cpu_ids[i], &cpuset);

		       if (sched_setaffinity(0, sizeof(cpuset), &cpuset) == -1) {
			       perror("sched_setaffinity");
			       exit(EXIT_FAILURE);
		       }

		       printf("Worker PID %d bound to CPU %d\n", getpid(), i);

		       worker_event_loop(server_fd);
		       exit(EXIT_SUCCESS);
		   /*default:
		       printf("Child is PID %jd\n", (intmax_t) pid);
		       puts("Parent exiting.");
		       exit(EXIT_SUCCESS);*/
		}
	}
}


int main(int argc, char** argvv){

	/*if (argc < 5) {
		printf("!!! Error - Not enough input arguments.\n");
		return EXIT_FAILURE;
	}*/

	setvbuf(stdout, NULL, _IONBF, 0); //???

	/*if (signal(SIGCHLD, SIG_IGN) == SIG_ERR) {
		perror("signal");
		return EXIT_FAILURE;
	}*/

	// one TCP listening server socket
	// accepts new connection
	int server_fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);//?
								      
	if (server_fd < 0) {
		perror("socket");
		return EXIT_FAILURE;
	}

	int opt = 1;
	setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

	if (fcntl(server_fd, F_SETFL, fcntl(server_fd, F_GETFL, 0) | O_NONBLOCK) < 0) {
		perror("nonblocking");
		return EXIT_FAILURE;
	}

	struct sockaddr_in addr = {0};

	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = INADDR_ANY;
	addr.sin_port = htons(PORT);

	if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("bind");
		return EXIT_FAILURE;
	}

	if (listen(server_fd, 1024) < 0) {
		perror("listen");
		return EXIT_FAILURE;
	}

	printf("Server listening on port %d\n", PORT);

	printf("parent process-id: %d\n",getpid());

	// create worker pool
	create_worker_pool(server_fd);

	pid_t pid;
	int status;

	while(true){

		pid = waitpid(-1,&status,0);

		if(pid > 0){
			printf("Worker %d terminated\n",pid);
		}

		if (pid < 0) {

			if (errno == EINTR)
			    continue;

			if (errno == ECHILD)
			    break;

			perror("waitpid");
			break;
		}

		if (WIFEXITED(status)) {
			printf("Worker %d exited with status %d\n", pid, WEXITSTATUS(status));
		} else if (WIFSIGNALED(status)) {
			printf("Worker %d killed by signal %d\n", pid, WTERMSIG(status));
		}
	}

	printf("*** All processes are completed. ***\n");

	return 0;

}
