#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int reap_child();

int main(int argc, char* argv[]) {
	//checking for right amt of arguments
	if (argc != 3) {
		printf("Must have 2 commandline arguments\n");
		return 1;
	}

	//max processes
	int max_process = atoi(argv[2]);
	if (max_process < 1) {
		printf("Max processes must be a positive int\n");
		return 1;
	}

	//opening file
	FILE *fp = fopen(argv[1], "r");
	if (fp == NULL) {
		perror(argv[1]);
		return 1;
	}
	
	//read lines from file
	char *line = NULL;
	size_t len = 0;
	int line_num = 0;
	int running = 0; //running processes
	while (getline(&line, &len, fp) != -1) {
		line_num++;

		//split line
		char *filename = strtok(line, " \n");
		char *url = strtok(NULL, " \n");
		char *secs = strtok(NULL, " \n"); 
		
		//blankline or messed up line handling
		if (filename == NULL || url == NULL) {
			continue;
		}

		//at limit, wait for slot to free up
		if (running >= max_process && reap_child()) {
			running--;
		}

		//actual proccesses
		pid_t pid = fork();
		if (pid < 0) {
			perror("fork failed");
			continue;
		} else if (pid == 0) {
			//in child
			fclose(fp);
			if (secs != NULL) {
				execlp("curl", "curl", "-m", secs, "-o", filename, "-s", url, (char *) NULL);
			} else {
				execlp("curl", "curl", "-o", filename, "-s", url, (char *)NULL);
			}
			perror("execlp for curl");
			exit(1);
		}
		running++;

		printf("process %d processing line #%d\n", (int)pid, line_num);
		fflush(stdout);
	}

	//reap everything still running
	while (running > 0 && reap_child()) {
		running--;
	}

	free(line);
	fclose(fp);
	return 0;
}

//waits for one child to finish, rets 1 if one is reaped, else 0
int reap_child() {
	pid_t pid;
	do {
		pid = wait(NULL);
	} while (pid == -1);
	 
	return pid != -1;
}

