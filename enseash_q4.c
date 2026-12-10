/*
 * enseash - ENSEA micro shell
 *
 * Question 4: show the exit code (or the signal) of the previous command
 * in the prompt.
 * (Question 2: read-eval-print loop. Question 3: "exit" and <ctrl>+d.)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT "enseash % "
/*
 * Prompts showing how the previous command ended (exit code or signal).
 * These are snprintf() formats: "%%" prints a single '%'.
 */
#define PROMPT_EXIT_FORMAT "enseash [exit:%d] %% "
#define PROMPT_SIGNAL_FORMAT "enseash [sign:%d] %% "
#define EXIT_COMMAND "exit"
#define EXIT_MESSAGE "Bye bye...\n"
#define NEWLINE "\n"

/* Upper bound used with strnlen(), larger than any message the shell prints. */
#define MAX_MESSAGE_SIZE 1024

/* Longest command line we accept, terminating '\0' included. */
#define MAX_COMMAND_SIZE 256

/* Room for the longest prompt, terminating '\0' included. */
#define MAX_PROMPT_SIZE 64

/* Value of "status" before any command has been run: plain prompt. */
#define NO_STATUS -1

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

/*
 * Display the prompt. status is the value filled by waitpid() for the
 * previous command, or NO_STATUS if no command has been run yet.
 * WIFEXITED/WEXITSTATUS give the exit code of a command that ended normally,
 * WIFSIGNALED/WTERMSIG the signal that killed it.
 */
static void display_prompt(int status)
{
    char prompt[MAX_PROMPT_SIZE];

    if (status == NO_STATUS) {
        write_message(STDOUT_FILENO, PROMPT);
        return;
    }

    if (WIFEXITED(status)) {
        snprintf(prompt, sizeof(prompt), PROMPT_EXIT_FORMAT, WEXITSTATUS(status));
    } else if (WIFSIGNALED(status)) {
        snprintf(prompt, sizeof(prompt), PROMPT_SIGNAL_FORMAT, WTERMSIG(status));
    } else {
        strncpy(prompt, PROMPT, sizeof(prompt));
    }
    write_message(STDOUT_FILENO, prompt);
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
 * Returns the status filled by waitpid(), or NO_STATUS if the command could
 * not be started or waited for.
 */
static int execute_command(const char *command)
{
    int status;
    pid_t pid = fork();

    if (pid == -1) {
        perror("fork");
        return NO_STATUS;
    }

    if (pid == 0) {
        execlp(command, command, (char *) NULL);
        perror(command);
        exit(EXIT_FAILURE);
    }

    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        return NO_STATUS;
    }
    return status;
}

int main(void)
{
    char command[MAX_COMMAND_SIZE];
    int status = NO_STATUS;

    display_welcome_message();

    while (1) {
        ssize_t length;

        display_prompt(status);
        length = read_command(command, sizeof(command));
        if (length == -1) {
            /* <ctrl>+d leaves the cursor after the prompt: start a new line. */
            write_message(STDOUT_FILENO, NEWLINE);
            break;
        }
        if (is_exit_command(command)) {
            break;
        }
        /*
         * An empty line just gives the prompt back, like bash, and keeps the
         * status of the last command that was actually run.
         */
        if (length > 0) {
            status = execute_command(command);
        }
    }

    display_exit_message();
    return EXIT_SUCCESS;
}
