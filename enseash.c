#include <unistd.h>
#include <string.h>
#include <stdlib.h>

#define MAX_MSG_LEN 256
#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit' .\n"
#define PROMPT_MSG "enseash %"

/* Writes a null-terminated string to standard output using system call write */
void display_message(const char *message) {
    size_t length = strnlen(message, MAX_MSG_LEN);
    write(STDOUT_FILENO, message, length);
}

int main(void) {
    display_message(WELCOME_MSG);
    display_message(PROMPT_MSG);

    return EXIT_SUCCESS;
}

