#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

#define MAX 1024
#define MAX_ARGS 64

// ---------- Single command ----------
void execute_single(char **args) {
    pid_t pid = fork();

    if (pid == 0) {
        execvp(args[0], args);
        perror("exec failed");
        exit(1);
    } else {
        wait(NULL);
    }
}

// ---------- Pipe ----------
void execute_pipe(char **left, char **right) {
    int fd[2];
    pipe(fd);

    if (fork() == 0) {
        dup2(fd[1], STDOUT_FILENO);
        close(fd[0]);
        close(fd[1]);
        execvp(left[0], left);
        perror("exec left failed");
        exit(1);
    }

    if (fork() == 0) {
        dup2(fd[0], STDIN_FILENO);
        close(fd[1]);
        close(fd[0]);
        execvp(right[0], right);
        perror("exec right failed");
        exit(1);
    }

    close(fd[0]);
    close(fd[1]);
    wait(NULL);
    wait(NULL);
}

// ---------- Redirection ----------
void execute_redirect(char **args, char *file, int mode) {
    pid_t pid = fork();

    if (pid == 0) {
        int fd;

        if (mode == 0)  // input <
            fd = open(file, O_RDONLY);
        else            // output >
            fd = open(file, O_WRONLY | O_CREAT | O_TRUNC, 0644);

        if (fd < 0) {
            perror("file open failed");
            exit(1);
        }

        dup2(fd, mode == 0 ? STDIN_FILENO : STDOUT_FILENO);
        close(fd);

        execvp(args[0], args);
        perror("exec failed");
        exit(1);
    } else {
        wait(NULL);
    }
}

// ---------- Main Shell ----------
int main() {
    char input[MAX];

    while (1) {
        printf("mini-shell> ");
        fgets(input, MAX, stdin);

        if (strncmp(input, "exit", 4) == 0)
            break;

        input[strcspn(input, "\n")] = 0; // remove newline

        // -------- Check pipe --------
        char *pipe_pos = strchr(input, '|');
        if (pipe_pos) {
            *pipe_pos = '\0';
            char *right_cmd = pipe_pos + 1;

            char *left[MAX_ARGS], *right[MAX_ARGS];

            int i = 0;
            left[i] = strtok(input, " ");
            while (left[i]) left[++i] = strtok(NULL, " ");

            i = 0;
            right[i] = strtok(right_cmd, " ");
            while (right[i]) right[++i] = strtok(NULL, " ");

            execute_pipe(left, right);
            continue;
        }

        // -------- Check redirection --------
        char *redir = strchr(input, '>');
        if (!redir) redir = strchr(input, '<');

        if (redir) {
            int mode = (*redir == '<') ? 0 : 1;
            *redir = '\0';
            char *file = redir + 1;

            while (*file == ' ') file++;

            char *args[MAX_ARGS];
            int i = 0;
            args[i] = strtok(input, " ");
            while (args[i]) args[++i] = strtok(NULL, " ");

            execute_redirect(args, file, mode);
            continue;
        }

        // -------- Normal command --------
        char *args[MAX_ARGS];
        int i = 0;
        args[i] = strtok(input, " ");
        while (args[i]) args[++i] = strtok(NULL, " ");

        execute_single(args);
    }

    return 0;
}
