#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_CMD_LEN 256
#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT_MSG "enseash % "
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

int is_exit_command(const char *command) {
    return strncmp(command, EXIT_CMD, MAX_CMD_LEN) == 0;
}

/* Forks a child process to execute a simple command without arguments */
void execute_command(const char *command) {
    pid_t pid = fork();

    if (pid < 0) {
        display_message(STDERR_FILENO, ERROR_FORK_MSG);
        return;
    }

    if (pid == 0) {
        /* Child process: replace image with the requested program */
        execlp(command, command, (char *)NULL);
        /* Only reached if execlp fails */
        display_message(STDERR_FILENO, ERROR_CMD_MSG);
        exit(EXIT_FAILURE);
    } else {
        /* Parent process: wait for child completion */
        wait(NULL);
    }
}

int main(void) {
    char command[MAX_CMD_LEN];

    display_message(STDOUT_FILENO, WELCOME_MSG);

    while (1) {
        display_message(STDOUT_FILENO, PROMPT_MSG);

        ssize_t bytes_read = read_command(command, MAX_CMD_LEN);
        if (bytes_read <= 0) {
            /* Ctrl+D (EOF) received */
            display_message(STDOUT_FILENO, NEWLINE_MSG);
            display_message(STDOUT_FILENO, EXIT_MSG);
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

        execute_command(command);
    }

    return EXIT_SUCCESS;
}

