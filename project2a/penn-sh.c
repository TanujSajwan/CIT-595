/* include these header files to use their functions */
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "tokenizer.h"
#include <fcntl.h>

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
void executeShell();
char **getCommandFromInput();
void killChildProcess();
void registerSignalHandlers();
void sigintHandler(int sig);
void writeToStdout(char *text);
void redirectionsSTDOUTtoFile(char *stdoutFile); 
void redirectionsSTDINtoFile(char *stdinFile); 

/* This is the main function.
 *
 * It will register the signal handlers via function call,
 * and call `executeShell` in a loop indefinitely.
 *
 * DO NOT modify this function, it is correctly implemented for you.
 */
int main(int argc, char **argv)
{
    registerSignalHandlers();

    while (1)
    {
        executeShell();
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
void executeShell()
{
    char **commandArray;
    int status;
    char miniShell[] = "penn-sh# ";
    writeToStdout(miniShell);

    commandArray = getCommandFromInput();

    if (commandArray != NULL)
    {
        childPid = fork();

        if (childPid < 0)
        {
            perror("Error in creating child process");
            free(commandArray);
            exit(EXIT_FAILURE);
        }
        if (childPid == 0) //child process
        {
            signal(SIGINT, SIG_IGN);
           
            //find redirection symbols
            char *stdoutFile = NULL;
            char *stdinFile = NULL;
            int tokCount = 0;
        
            while(commandArray[tokCount] != NULL)
            {
                tokCount++;
            }

            for(int i = 0; i < tokCount; i++)
            {
                if(strcmp(commandArray[i], ">") == 0)
                {
                    if(stdoutFile != NULL)
                    {
                        writeToStdout("Invalid: Multiple standard output redirects\n");
                        exit(EXIT_FAILURE);
                    }
                    if( i + 1 < tokCount)
                    {
                        stdoutFile = commandArray[i+1];
                        commandArray[i] = NULL; //end of command
                        redirectionsSTDOUTtoFile(stdoutFile);
                    }
                    else
                    {
                        writeToStdout("Error: No output file specified for redirection\n");
                        exit(EXIT_FAILURE);
                    }
                 }
                else if(strcmp(commandArray[i], "<") == 0)
                {
                    if(stdinFile != NULL)
                    {
                        writeToStdout("Invalid: Multiple standard input redirects or redirect in invalid location\n");
                        exit(EXIT_FAILURE);
                    }
                    if(i + 1 < tokCount)
                    {
                        stdinFile = commandArray[i+1];
                        commandArray[i] = NULL; //end of command
                        redirectionsSTDINtoFile(stdinFile);
                    }
                    else
                    {
                        writeToStdout("Error: No input file specified for redirection\n");
                        exit(EXIT_FAILURE);
                    }
                }
            }

            if (execvp(commandArray[0], commandArray) == -1)
            {
                perror("Error in execve");
                free(commandArray);
                exit(EXIT_FAILURE);
            }
        }
        else
        { //parent process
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

    free(commandArray);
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
char **getCommandFromInput()
{
    char userInput[INPUT_SIZE]; 

    int numBytes = read(STDIN_FILENO, userInput, INPUT_SIZE - 1);

    if (numBytes < 0)
    {
        perror("Error in read");
        exit(EXIT_FAILURE);
    }
    else if (numBytes == 0)
    {
        exit(EXIT_SUCCESS);
    }
    userInput[numBytes] = '\0'; // terminate user input with null character

    int startIndex = 0;
    int endIndex = numBytes - 1;

    // find user input start and end index after removing leading and trailing spaces, new lines and tabs
    while (userInput[startIndex] == ' ' || userInput[startIndex] == '\t' || userInput[startIndex] == '\n')
    {
        startIndex++;
    }
    
    while (endIndex >= startIndex && (endIndex == ' ' || endIndex == '\t' || endIndex == '\n' ))
    {
        endIndex--;
    }
    userInput[endIndex + 1] = '\0'; //terminate after last non space character

    //move array elements to new start index
    int index  = 0;
    for(int i = startIndex; i <= endIndex; i++)
    {
        userInput[index++] = userInput[i];
    }
    userInput[index] = '\0'; //terminate the string

    // parse command to tokens and assign each token to a tokenList
    char *command = userInput;
    TOKENIZER *tokenizer;
    char *token;
    int tokCount = 0;
    char **tokenList = malloc(sizeof(char*) * (INPUT_SIZE +1)); //array to store individual token  
    if(tokenList == NULL)
    {
        perror("Error in malloc");
        exit(EXIT_FAILURE);
    }  

    tokenizer = init_tokenizer(command);
    while ((token = get_next_token(tokenizer)) != NULL)
    {
        tokenList[tokCount++] = token;
    }
    tokenList[tokCount] = '\0';

    free_tokenizer(tokenizer);

    return tokenList;    
}

/*
*open the file stdoutFile for writing and redirect standard output to this file
*If any error in opening file, exit with failure
*
*use dup2 to redirect standard output to this file
*close the file descriptor after duplicating
*/
void redirectionsSTDOUTtoFile(char *stdoutFile)
{
    int stdoutFd = open(stdoutFile, O_CREAT | O_WRONLY | O_TRUNC, 0644);
    if (stdoutFd < 0)
    {
        perror("Error: in opening output file");
        exit(EXIT_FAILURE);
    }
    dup2(stdoutFd, STDOUT_FILENO);
    close(stdoutFd);
}

/*
*open the file stdinFile for reading and redirect standard input to this file
*If any error in opening file, exit with failure
*
*use dup2 to redirect standard input to this file
*close the file descriptor after duplicating
*/
void redirectionsSTDINtoFile(char *stdinFile)
{
    int stdinFd = open(stdinFile, O_RDONLY);
    if (stdinFd < 0)
    {
        perror("Error: in opening output file");
        exit(EXIT_FAILURE);
    }
    dup2(stdinFd, STDIN_FILENO);
    close(stdinFd);
}
