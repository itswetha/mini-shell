#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

#define MAX_INPUT 1024
#define MAX_ARGS  64

void parse(char *input, char **args, char **outfile, char **infile) {
    *outfile = NULL;
    *infile = NULL;
    int i = 0;
    char *token = strtok(input, " \t");
    while (token != NULL) {
        if (strcmp(token, ">") == 0) {
            *outfile = strtok(NULL, " \t");
        } else if (strcmp(token, "<") == 0) {
            *infile = strtok(NULL, " \t");
        } else {
            args[i++] = token;
        }
        token = strtok(NULL, " \t");
    }
    args[i] = NULL;
}

void run_piped(char *left, char *right) {
    int pipefd[2];
    pipe(pipefd);  // pipefd[0] = read end, pipefd[1] = write end

    char *args[MAX_ARGS];
    char *dummy1, *dummy2;

    // Left side: ls
    pid_t pid1 = fork();
    if (pid1 == 0) {
        dup2(pipefd[1], STDOUT_FILENO); // stdout → pipe write end
        close(pipefd[0]);
        close(pipefd[1]);
        parse(left, args, &dummy1, &dummy2);
        execvp(args[0], args);
        perror("exec left");
        exit(1);
    }

    // Right side: grep
    pid_t pid2 = fork();
    if (pid2 == 0) {
        dup2(pipefd[0], STDIN_FILENO);  // stdin ← pipe read end
        close(pipefd[1]);
        close(pipefd[0]);
        parse(right, args, &dummy1, &dummy2);
        execvp(args[0], args);
        perror("exec right");
        exit(1);
    }

    // Parent closes both ends and waits
    close(pipefd[0]);
    close(pipefd[1]);
    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);
}

int main() {
    char input[MAX_INPUT];
    char *args[MAX_ARGS];
    char *outfile, *infile;

    while (1) {
        printf("mysh> ");
        fflush(stdout);

        if (!fgets(input, sizeof(input), stdin)) break;
        input[strcspn(input, "\n")] = 0;

        if (strlen(input) == 0) continue;
        if (strcmp(input, "exit") == 0) break;

        if (strncmp(input, "cd ", 3) == 0) {
            if (chdir(input + 3) != 0) perror("cd");
            continue;
        }

        // Check for pipe
        char *pipe_pos = strchr(input, '|');
        if (pipe_pos) {
            *pipe_pos = '\0';          // split string at |
            run_piped(input, pipe_pos + 1);
            continue;
        }

        // Normal command with optional redirection
        parse(input, args, &outfile, &infile);

        pid_t pid = fork();
        if (pid == 0) {
            if (outfile) {
                int fd = open(outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd < 0) { perror("open"); exit(1); }
                dup2(fd, STDOUT_FILENO);
                close(fd);
            }
            if (infile) {
                int fd = open(infile, O_RDONLY);
                if (fd < 0) { perror("open"); exit(1); }
                dup2(fd, STDIN_FILENO);
                close(fd);
            }
            execvp(args[0], args);
            perror("exec");
            exit(1);
        } else if (pid > 0) {
            waitpid(pid, NULL, 0);
        } else {
            perror("fork");
        }
    }

    return 0;
}

