#include "handle_workers_pool.h"


void create_worker_pool(int server_fd, struct shm_buffer_t *shm_buffer) {

	pid_t pid;

	cpu_set_t cpuset;
	CPU_ZERO(&cpuset);

	if(sched_getaffinity(0, sizeof(cpuset), &cpuset) == -1){
		perror("sched_getaffinity");
		exit(EXIT_FAILURE);
	}

	int cpu_ids[CPU_SETSIZE];
	int cpu_count = 0;

	// number of available CPU cores = number of workers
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

		       worker_event_loop(server_fd, shm_buffer);
		       exit(EXIT_SUCCESS);
		}
	}
}

void handle_worker_termination(void) {

	pid_t pid;
	int status;

	for (;;) {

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
}
