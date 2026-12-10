/*
 * enseash - ENSEA micro shell
 *
 * Question 3: leave the shell with the "exit" command or <ctrl>+d.
 * (Question 2: read-eval-print loop running simple commands.)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT "enseash % "
#define EXIT_COMMAND "exit"
#define EXIT_MESSAGE "Bye bye...\n"
#define NEWLINE "\n"

/* Upper bound used with strnlen(), larger than any message the shell prints. */
#define MAX_MESSAGE_SIZE 1024

/* Longest command line we accept, terminating '\0' included. */
#define MAX_COMMAND_SIZE 256

/*
 * Write a whole null-terminated string to a file descriptor.
 * write() may send fewer bytes than requested, so we loop until everything
 * has been written. The shell is useless without its output, so a write
 * error is fatal.
 */
static void write_message(int fd, const char *message)
{
    size_t remaining = strnlen(message, MAX_MESSAGE_SIZE);

    while (remaining > 0) {
        ssize_t written = write(fd, message, remaining);

        if (written == -1) {
            perror("write");
            exit(EXIT_FAILURE);
        }
        message += written;
        remaining -= (size_t) written;
    }
}

static void display_welcome_message(void)
{
    write_message(STDOUT_FILENO, WELCOME_MESSAGE);
}

static void display_prompt(void)
{
    write_message(STDOUT_FILENO, PROMPT);
}

static void display_exit_message(void)
{
    write_message(STDOUT_FILENO, EXIT_MESSAGE);
}

/*
 * Read one command line from standard input into command (size bytes).
 * The trailing newline is removed so the string can be passed to exec.
 * Returns the length of the command, or -1 at end of input (<ctrl>+d).
 */
static ssize_t read_command(char *command, size_t size)
{
    ssize_t length = read(STDIN_FILENO, command, size - 1);

    if (length == -1) {
        perror("read");
        exit(EXIT_FAILURE);
    }
    if (length == 0) {
        return -1;
    }

    command[length] = '\0';
    if (command[length - 1] == '\n') {
        length--;
        command[length] = '\0';
    }
    return length;
}

/*
 * True if the command is exactly "exit". Comparing sizeof(EXIT_COMMAND)
 * bytes includes the terminating '\0', so "exitfoo" is not taken for "exit".
 */
static int is_exit_command(const char *command)
{
    return strncmp(command, EXIT_COMMAND, sizeof(EXIT_COMMAND)) == 0;
}

/*
 * Run a command without arguments in a child process and wait for it.
 * execlp() searches the PATH, so "fortune" or "date" work as in a real shell.
 * The child only returns from execlp() on failure: it then reports the error
 * and exits, so the shell itself keeps running.
 */
static void execute_command(const char *command)
{
    pid_t pid = fork();

    if (pid == -1) {
        perror("fork");
        return;
    }

    if (pid == 0) {
        execlp(command, command, (char *) NULL);
        perror(command);
        exit(EXIT_FAILURE);
    }

    if (waitpid(pid, NULL, 0) == -1) {
        perror("waitpid");
    }
}

int main(void)
{
    char command[MAX_COMMAND_SIZE];

    display_welcome_message();

    while (1) {
        ssize_t length;

        display_prompt();
        length = read_command(command, sizeof(command));
        if (length == -1) {
            /* <ctrl>+d leaves the cursor after the prompt: start a new line. */
            write_message(STDOUT_FILENO, NEWLINE);
            break;
        }
        if (is_exit_command(command)) {
            break;
        }
        /* An empty line just gives the prompt back, like bash. */
        if (length > 0) {
            execute_command(command);
        }
    }

    display_exit_message();
    return EXIT_SUCCESS;
}
