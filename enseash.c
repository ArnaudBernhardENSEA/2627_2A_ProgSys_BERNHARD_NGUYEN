#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_CMD_LEN 256
#define MAX_PROMPT_LEN 64
#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT_DEFAULT "enseash % "
#define PROMPT_EXIT_FMT "enseash [exit:%d] %% "
#define PROMPT_SIGN_FMT "enseash [sign:%d] %% "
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

/* Displays the prompt including the previous command's exit code or signal */
void display_prompt(int has_status, int status) {
    char prompt[MAX_PROMPT_LEN];

    if (!has_status) {
        display_message(STDOUT_FILENO, PROMPT_DEFAULT);
        return;
    }

    if (WIFEXITED(status)) {
        snprintf(prompt, MAX_PROMPT_LEN, PROMPT_EXIT_FMT, WEXITSTATUS(status));
    } else if (WIFSIGNALED(status)) {
        snprintf(prompt, MAX_PROMPT_LEN, PROMPT_SIGN_FMT, WTERMSIG(status));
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

/* Checks if the user entered the built-in exit command */
int is_exit_command(const char *command) {
    return strncmp(command, EXIT_CMD, MAX_CMD_LEN) == 0;
}

/* Forks a child process to execute a command and stores its termination status */
int execute_command(const char *command, int *status) {
    pid_t pid = fork();

    if (pid < 0) {
        display_message(STDERR_FILENO, ERROR_FORK_MSG);
        return 0;
    }

    if (pid == 0) {
        /* Child process: replace image with the requested program */
        execlp(command, command, (char *)NULL);
        /* Only reached if execlp fails */
        display_message(STDERR_FILENO, ERROR_CMD_MSG);
        exit(EXIT_FAILURE);
    } else {
        /* Parent process: wait for child completion and capture status */
        wait(status);
        return 1;
    }
}

int main(void) {
    char command[MAX_CMD_LEN];
    int last_status = 0;
    int has_status = 0;

    display_message(STDOUT_FILENO, WELCOME_MSG);

    while (1) {
        display_prompt(has_status, last_status);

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

        /* Skip empty commands (user just pressed Enter) */
        if (strnlen(command, MAX_CMD_LEN) == 0) {
            continue;
        }

        if (is_exit_command(command)) {
            display_message(STDOUT_FILENO, EXIT_MSG);
            break;
        }

        if (execute_command(command, &last_status)) {
            has_status = 1;
        }
    }

    return EXIT_SUCCESS;
}
