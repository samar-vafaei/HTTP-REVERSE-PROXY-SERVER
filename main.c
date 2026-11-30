
#include <stdbool.h>
#include <signal.h>
#include <fcntl.h>
#include <netdb.h>

#include "handle_logs.h"
#include "handle_workers_pool.h"


int create_upstream_socket(const char *hostname, const char *port) {

    struct addrinfo hints = {0};
    struct addrinfo *result, *rp;

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    int ret = getaddrinfo(hostname, port, &hints, &result);

    if (ret != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(ret));
        return -1;
    }

    int sockfd = -1;

    for (rp = result; rp != NULL; rp = rp->ai_next) {

        sockfd = socket(rp->ai_family, rp->ai_socktype | SOCK_NONBLOCK | SOCK_CLOEXEC, rp->ai_protocol);

        if (sockfd == -1)
            continue;

        ret = connect(sockfd, rp->ai_addr, rp->ai_addrlen);

        if (ret == 0) {
            // Connected immediately
            break;
        }

        if (errno == EINPROGRESS) {
            // Connection is being established asynchronously
            break;
        }

        close(sockfd);
        sockfd = -1;
    }

    freeaddrinfo(result);

    return sockfd;
}


int main(int argc, char** argv) {

	if (argc < 5) {
		printf("!!! Error - Not enough input arguments.\n");
		return EXIT_FAILURE;
	}

	int PORT;
	if (!strcmp(argv[1],"--inbound")) {

		char* separator = strrchr(argv[2], ':');

		if (separator != NULL) {
			PORT = atoi(separator + 1);
		}
	}

	// client-side: TCP listening server socket
	int server_fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
								      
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

	// backend server-side socket
	int upstream_fd;
	if (!strcmp(argv[3],"--outbound")) 
		upstream_fd = create_upstream_socket(argv[4], "80");

	if (upstream_fd == -1) {
		perror("Could not connect to upstream");
		return EXIT_FAILURE;
	}

	// initialize shared memory buffer
	struct shm_buffer_t *shm_buffer = shm_buffer_init();

	if (!shm_buffer)
		return EXIT_FAILURE;

	// create worker pool
	create_worker_pool(server_fd, shm_buffer);

	// handle worker termination 
	handle_worker_termination();

	// release shared memory buffer
	shm_buffer_exit(shm_buffer);

	close(server_fd);
	close(upstream_fd);

	return 0;
}
