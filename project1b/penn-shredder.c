/* include these header files to use their functions */
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

/* Macro to universaly define the size of the input.
 *
 * The compiler will replace all instances of this macro with the value.
 *
 * This helps avoid "magic numbers", which you should avoid in your code.
 */
#define INPUT_SIZE 1024

/* This is declared outside of main, so it is a global variable.
 *
 * This is the ONLY global variable you are allowed to use.
 *
 * You must ensure that this value is updated when appropriate.
 *
 * In general, avoid the use of global variables in any code you write.
 */
pid_t childPid = 0;

/* In C, you must declare the function before
 * it is used elsewhere in your program.
 *
 * By defining them at the top of the program, you avoid
 * implied declaration warnings (the compiler will guess that the return value is an int).
 *
 * This is normally implemented as a header (.h) file.
 *
 * You may choose to refactor this into a header file,
 * as long as you update your makefile correctly.
 */
void alarmHandler(int sig);
void executeShell(int timeout);
void getCommandFromInput(char *);
void killChildProcess();
void registerSignalHandlers();
void sigintHandler(int sig);
void writeToStdout(char *text);

/* This is the main function.
 *
 * It will register the signal handlers via function call,
 * check for a timeout (for project1b),
 * and call `executeShell` in a loop indefinitely.
 *
 * DO NOT modify this function, it is correctly implemented for you.
 */
int main(int argc, char **argv)
{
    registerSignalHandlers();

    int timeout = 0;
    if (argc == 2)
    {
        timeout = atoi(argv[1]);
    }

    if (timeout < 0)
    {
        writeToStdout("Invalid input detected. Ignoring timeout value.\n");
        timeout = 0;
    }

    while (1)
    {
        executeShell(timeout);
    }

    return 0;
}

/* Sends SIGKILL signal to the child process identified by `childPid`.
 *
 * It will check for system call errors and exit penn-shredder program if
 * there is an error.
 *
 * DO NOT modify this function, it is correctly implemented for you.
 */
void killChildProcess()
{
    if (kill(childPid, SIGKILL) == -1)
    {
        perror("Error in kill");
        exit(EXIT_FAILURE);
    }
}

/* Signal handler for SIGALRM.
 *
 * Kills the child process if childPid is non-zero.
 * 
 * Takes no action if the child process does not exist.
 * 
 * Takes no action on parent process and its execution.
 *
 * Its then print out penn-shredder's catchphrase to standard output.
 *
 * And then cancel the alarm by passing zero to alarm signal.
 */
void alarmHandler(int sig)
{
    if (sig == SIGALRM)
    {
        if (childPid != 0)
        {
            killChildProcess();
            writeToStdout("Bwahaha ... tonight I dine on turtle soup\n");
            alarm(0);
        }
    }
}

/* Signal handler for SIGINT.
 *
 * Kills the child process if childPid is non-zero.
 *
 * Takes no action if the child process does not exist.
 *
 * Takes no action on parent process and its execution.
 *
 * When a user enters Control+C, this sends the SIGINT signal to the program.
 * If this function is registered to run on SIGINT,
 * it will run the function body instead of the default behaviour.
 * Read the manual pages for signal (section 7) to see the default behaviour of all signals.
 *
 * DO NOT modify this function, it is correctly implemented for you.
 */
void sigintHandler(int sig)
{
    if (childPid != 0)
    {
        killChildProcess();
    }
}

/* Registers SIGALRM and SIGINT handlers with corresponding functions.
 *
 * Checks for SIGALRM signal based on timer set using alarm system call.
 *
 * Checks for system call failure and exits program if
 * there is an error.
 *
 * The SIGINT portion is implemented correctly for you.
 */
void registerSignalHandlers()
{
    if (signal(SIGINT, sigintHandler) == SIG_ERR)
    {
        perror("Error in signal");
        exit(EXIT_FAILURE);
    }
    if (signal(SIGALRM, alarmHandler) == SIG_ERR)
    {
        perror("Error in signal");
        exit(EXIT_FAILURE);
    }
}

/* Allocate heap memory for user input. 
 *
 * Prints the shell prompt and waits for user input.
 *
 * Starts alarm with timeout value entered by user
 * while executing penn-shredder executable.
 *
 * Then it validates user input to make sure its not NULL,
 * not just new line and not of zero length.
 *
 * It then creates a child process and exits if there is
 * an error creating child process.
 *
 * Parent process waits for child process to finish.
 *
 * Child process ignores SIGINT signal and executes
 * user input. It exits if any error in execution.
 *
 * After child process finishes, parent process continues
 * and set childPid to zero.
 *
 * At last it cancels the alarm and frees up the allocated heap memory.
 */
void executeShell(int timeout)
{
    char *command = (char *)malloc(INPUT_SIZE);
    int status;
    char miniShell[] = "penn-shredder# ";
    writeToStdout(miniShell);

    getCommandFromInput(command);
    alarm(timeout);

    if (command != NULL && command[0] != '\n' && strlen(command) != 0)
    {

        childPid = fork();

        if (childPid < 0)
        {
            perror("Error in creating child process");
            exit(EXIT_FAILURE);
        }
        if (childPid == 0)
        {
            signal(SIGINT, SIG_IGN);

            char *const envVariables[] = {NULL};
            char *const args[] = {command, NULL};
            if (execve(command, args, envVariables) == -1)
            {
                perror("Error in execve");
                exit(EXIT_FAILURE);
            }
        }
        else
        {
            do
            {
                if (wait(&status) == -1)
                {
                    perror("Error in child process termination");
                    exit(EXIT_FAILURE);
                }
            } while (!WIFEXITED(status) && !WIFSIGNALED(status));
            childPid = 0;
        }
    }

    alarm(0);
    free(command);
}

/* Writes particular text to standard output.
 *
 * Exits penn-shredder if the system call `write` fails.
 *
 * DO NOT modify this function, it is correctly implemnted for you.
 */
void writeToStdout(char *text)
{
    if (write(STDOUT_FILENO, text, strlen(text)) == -1)
    {
        perror("Error in write");
        exit(EXIT_FAILURE);
    }
}

/* Reads input from standard input using `read` system call.
 * You are not permitted to use other functions like `fgets`.
 *
 * If there is an issue with read, it exits with failure.
 *
 * If the user enters Control+D without text from the keyboard,
 * penn-shredder exits immediately.
 *
 * If the user enters text followed by Control+D,
 * penn-shredder does not exit and does not report an error.
 *
 * Note specifically that Control+D represents End-Of-File (EOF).
 * This is not a character that can be read.  It just tells `read` that
 * there is no more data to read from the keyboard.
 *
 * If user input is valid, it then terminates it with null terminator.
 *
 * It then removes trailing spcaes, new lines, tabs and leading spaces
 * from the user input.
 */
void getCommandFromInput(char *commandPtr)
{
    int numBytes = read(STDIN_FILENO, commandPtr, INPUT_SIZE - 1);

    if (numBytes < 0)
    {
        perror("Error in read");
        exit(EXIT_FAILURE);
    }
    else if (numBytes == 0)
    {
        free(commandPtr);
        writeToStdout("\n");
        exit(0);
    }
    else if (numBytes > 0)
    {
        commandPtr[numBytes] = '\0';

        int trailingSpaceCount = strlen(commandPtr) - 1;

        while (trailingSpaceCount > 0)
        {
            if (commandPtr[trailingSpaceCount] == ' ' ||
                commandPtr[trailingSpaceCount] == '\n' ||
                commandPtr[trailingSpaceCount] == '\t')
            {
                trailingSpaceCount--;
            }
            else
                break;
        }
        commandPtr[trailingSpaceCount + 1] = '\0';

        int leadingSpaceCount = 0;

        while (commandPtr[leadingSpaceCount] == ' ' ||
               commandPtr[leadingSpaceCount] == '\t')
        {
            leadingSpaceCount++;
        }
        if (leadingSpaceCount != 0)
        {
            int i = 0;
            while (commandPtr[leadingSpaceCount + i] != '\0')
            {
                commandPtr[i] = commandPtr[leadingSpaceCount + i];
                i++;
            }
            commandPtr[i] = '\0';
        }
    }
}
