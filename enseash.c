#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define MAX_CMD_LEN 256
#define MAX_PROMPT_LEN 64
#define MAX_ARGS 32
#define MS_PER_SEC 1000L
#define NS_PER_MS 1000000L

#define ARG_DELIMITERS " \t"
#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT_DEFAULT "enseash % "
#define PROMPT_EXIT_FMT "enseash [exit:%d|%ldms] %% "
#define PROMPT_SIGN_FMT "enseash [sign:%d|%ldms] %% "
#define EXIT_CMD "exit"
#define EXIT_MSG "Bye bye...\n"
#define NEWLINE_MSG "\n"
#define ERROR_CMD_MSG "Command not found\n"
#define ERROR_FORK_MSG "Fork failed\n"

/* Writes a null-terminated string to a given file descriptor */
void display_message(int fd, const char *message) {
    size_t length = strnlen(message, MAX_CMD_LEN);
    write(fd, message, length);
}

/* Computes elapsed time in milliseconds between two timespec timestamps */
long compute_elapsed_ms(struct timespec start, struct timespec end) {
    long sec_diff = end.tv_sec - start.tv_sec;
    long nsec_diff = end.tv_nsec - start.tv_nsec;
    return (sec_diff * MS_PER_SEC) + (nsec_diff / NS_PER_MS);
}

/* Displays the prompt with previous command status and execution time */
void display_prompt(int has_status, int status, long elapsed_ms) {
    char prompt[MAX_PROMPT_LEN];

    if (!has_status) {
        display_message(STDOUT_FILENO, PROMPT_DEFAULT);
        return;
    }

    if (WIFEXITED(status)) {
        snprintf(prompt, MAX_PROMPT_LEN, PROMPT_EXIT_FMT, WEXITSTATUS(status), elapsed_ms);
    } else if (WIFSIGNALED(status)) {
        snprintf(prompt, MAX_PROMPT_LEN, PROMPT_SIGN_FMT, WTERMSIG(status), elapsed_ms);
    } else {
        snprintf(prompt, MAX_PROMPT_LEN, "%s", PROMPT_DEFAULT);
    }

    display_message(STDOUT_FILENO, prompt);
}

/* Reads a command from stdin and strips the trailing newline */
ssize_t read_command(char *buffer, size_t max_len) {
    ssize_t bytes_read = read(STDIN_FILENO, buffer, max_len - 1);
    if (bytes_read <= 0) {
        return bytes_read;
    }

    /* Replace trailing newline with null terminator */
    if (buffer[bytes_read - 1] == '\n') {
        buffer[bytes_read - 1] = '\0';
    } else {
        buffer[bytes_read] = '\0';
    }

    return bytes_read;
}

/* Splits a command string into a NULL-terminated array of arguments */
int parse_command(char *command, char *argv[], int max_args) {
    int argc = 0;
    char *token = strtok(command, ARG_DELIMITERS);

    while (token != NULL && argc < max_args - 1) {
        argv[argc++] = token;
        token = strtok(NULL, ARG_DELIMITERS);
    }
    argv[argc] = NULL;

    return argc;
}

/* Checks if the user entered the built-in exit command */
int is_exit_command(const char *command) {
    return strncmp(command, EXIT_CMD, MAX_CMD_LEN) == 0;
}

/* Forks a child to execute a command with arguments, capturing status and time */
int execute_command(char *argv[], int *status, long *elapsed_ms) {
    struct timespec start_time;
    struct timespec end_time;

    clock_gettime(CLOCK_MONOTONIC, &start_time);

    pid_t pid = fork();
    if (pid < 0) {
        display_message(STDERR_FILENO, ERROR_FORK_MSG);
        return 0;
    }

    if (pid == 0) {
        /* Child process: replace image with program and its arguments */
        execvp(argv[0], argv);
        /* Only reached if execvp fails */
        display_message(STDERR_FILENO, ERROR_CMD_MSG);
        exit(EXIT_FAILURE);
    } else {
        /* Parent process: wait for child and stop the timer */
        wait(status);
        clock_gettime(CLOCK_MONOTONIC, &end_time);
        *elapsed_ms = compute_elapsed_ms(start_time, end_time);
        return 1;
    }
}

int main(void) {
    char command[MAX_CMD_LEN];
    char *argv[MAX_ARGS];
    int last_status = 0;
    long last_elapsed_ms = 0;
    int has_status = 0;

    display_message(STDOUT_FILENO, WELCOME_MSG);

    while (1) {
        display_prompt(has_status, last_status, last_elapsed_ms);

        ssize_t bytes_read = read_command(command, MAX_CMD_LEN);
        if (bytes_read == 0) {
            /* Ctrl+D (EOF) received */
            display_message(STDOUT_FILENO, NEWLINE_MSG);
            display_message(STDOUT_FILENO, EXIT_MSG);
            break;
        }
        if (bytes_read < 0) {
            break;
        }

        /* Parse command into arguments; skip if empty or only spaces */
        int argc = parse_command(command, argv, MAX_ARGS);
        if (argc == 0) {
            continue;
        }

        if (is_exit_command(argv[0])) {
            display_message(STDOUT_FILENO, EXIT_MSG);
            break;
        }

        if (execute_command(argv, &last_status, &last_elapsed_ms)) {
            has_status = 1;
        }
    }

    return EXIT_SUCCESS;
}
