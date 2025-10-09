/* include these header files to use their functions */
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include "tokenizer.h"
#include <stdbool.h>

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
void writeToStderr(char *text);
void redirectionsSTDOUTtoFile(char *stdoutFile);
void redirectionsSTDINtoFile(char *stdinFile);
void freeAllocatedHeapMemory(char **commandArray);
void executeRedirectionCommand(char **commandArray);
char **createArrayOfTokensBeforePipe(char **commandArray);
char **createArrayOfTokensAfterPipe(char **commandArray);
char **redirectionsPipeWriterProcess(char **commandArray);
char **redirectionsPipeReaderProcess(char **commandArray);

/* This is the main function.
 *
 * It will register the signal handlers via 'registerSignalHandlers'
 * function call and call 'executeShell' in a loop indefinitely.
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

/* Sends SIGKILL signal to the child process identified by 'childPid'.
 *
 * It will check for system call errors and exit penn-sh program if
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

/* Registers SIGINT handler.
 *
 * Checks for system call failure and exits program if there is an error.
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

/* Prints the shell prompt penn-sh# and calls 'getCommandFromInput' 
 * to read inputs from user and waits for user input.
 *
 * It receives user input in array of tokens and then validates 
 * it to make sure its not NULL.
 * 
 * If user input is not valid, it frees up the heap memory 
 * and prints the penn-sh# prompt again.
 * 
 * If user input is valid, it checks whether user input has 
 * pipe symbol.
 * 
 * If pipe symbol do not exist in user command, it calls 
 * 'executeRedirectionCommand' function to execute the 
 * user command as per project 1a.
 *
 * If pipe symbol exist, then it calls 'createArrayOfTokensBeforePipe'
 * function to get first array of tokens before pipe symbol and
 * 'createArrayOfTokensAfterPipe' function to get second array of tokens 
 * after the pipe symbol.
 * Then it creates pipe with 2 file descriptors for read and write.
 *
 * It then creates first child and calls 'redirectionsPipeWriterProcess' 
 * function to validate user input before pipe (first array) and get 
 * arguments to execute. 
 * Then it frees up the heap memory and exits.
 *
 * Concurrently it creates second child and calls  'redirectionsPipeReaderProcess'
 * function to validate user input after pipe (secnd array) and get
 * arguments to execute. 
 * Then it frees up the heap memory and exits. 
 * 
 * Program exits if any error in creating child process.
 * 
 * close the pipe writer and reader end in parent process. *
 * Parent process waits for individual child processes to finish.
 * After child process finishes, parent process continues and sets
 * childPid to 0 and frees up the heap memory.
 */
void executeShell()
{
    char **commandArray;
    int status1;
    int status2;
    char miniShell[] = "penn-sh# ";
    writeToStdout(miniShell);
    bool isPipe = false;
    commandArray = getCommandFromInput();

    if (commandArray != NULL && commandArray[0] != NULL)
    {
        //pipe symbol check in user input
        for (int i = 0; commandArray[i] != NULL; i++)
        {
            if (strcmp(commandArray[i], "|") == 0)
            {
                isPipe = true;
                break;
            }
        }

        if (isPipe)
        {
            //split user input into two arrays before and after pipe symbol
            char **commandArray1 = createArrayOfTokensBeforePipe(commandArray);
            char **commandArray2 = createArrayOfTokensAfterPipe(commandArray);

            int fd[2];
            if (pipe(fd) == -1)
            {
                perror("Error in pipe");
                freeAllocatedHeapMemory(commandArray1);
                freeAllocatedHeapMemory(commandArray2);
                freeAllocatedHeapMemory(commandArray);
                exit(EXIT_FAILURE);
            }

            //create first child (writer process)
            pid_t childPid1 = fork();
            if (childPid1 < 0)
            {
                perror("Error in creating child process");
                freeAllocatedHeapMemory(commandArray1);
                freeAllocatedHeapMemory(commandArray2);
                freeAllocatedHeapMemory(commandArray);
                exit(EXIT_FAILURE);
            }

            if (childPid1 == 0)
            {
                char **args1;

                args1 = redirectionsPipeWriterProcess(commandArray1);

                close(fd[0]); 
                if(dup2(fd[1], STDOUT_FILENO) == -1)
                {
                    perror("Error in dup2");
                    freeAllocatedHeapMemory(args1);
                    freeAllocatedHeapMemory(commandArray1);
                    freeAllocatedHeapMemory(commandArray2);
                    freeAllocatedHeapMemory(commandArray);
                    exit(EXIT_FAILURE);
                }                
                close(fd[1]);

                if (execvp(args1[0], args1) == -1)
                {
                    perror("Error in execve");
                    freeAllocatedHeapMemory(args1);
                    freeAllocatedHeapMemory(commandArray1);
                    freeAllocatedHeapMemory(commandArray2);
                    freeAllocatedHeapMemory(commandArray);
                    exit(EXIT_FAILURE);
                }
                
                freeAllocatedHeapMemory(args1);
            }

            //create second child (reader process)
            pid_t childPid2 = fork();
            if (childPid2 < 0)
            {
                perror("Error in creating child process");
                freeAllocatedHeapMemory(commandArray1);
                freeAllocatedHeapMemory(commandArray2);
                freeAllocatedHeapMemory(commandArray);
                exit(EXIT_FAILURE);
            }

            if (childPid2 == 0)
            {
                char **args2;

                args2 = redirectionsPipeReaderProcess(commandArray2);

                close(fd[1]);
                if(dup2(fd[0], STDIN_FILENO) == -1)
                {
                    perror("Error in dup2");
                    freeAllocatedHeapMemory(args2);
                    freeAllocatedHeapMemory(commandArray1);
                    freeAllocatedHeapMemory(commandArray2);
                    freeAllocatedHeapMemory(commandArray);
                    exit(EXIT_FAILURE);
                }
                close(fd[0]);

                if (execvp(args2[0], args2) == -1)
                {
                    perror("Error in execve");
                    freeAllocatedHeapMemory(args2);
                    freeAllocatedHeapMemory(commandArray1);
                    freeAllocatedHeapMemory(commandArray2);
                    freeAllocatedHeapMemory(commandArray);
                    exit(EXIT_FAILURE);
                }

                freeAllocatedHeapMemory(args2);
            }

            //close both ends of pipe for parent process
            close(fd[0]);
            close(fd[1]);

            do {
                if (waitpid(childPid1, &status1, 0) == -1) {
                    perror("Error in child process termination");
                    exit(EXIT_FAILURE);
                }
            } while (!WIFEXITED(status1) && !WIFSIGNALED(status1));

            do {
                if (waitpid(childPid2, &status2, 0) == -1) {
                    perror("Error in child process termination");
                    exit(EXIT_FAILURE);
                }
            } while (!WIFEXITED(status2) && !WIFSIGNALED(status2));

            childPid1 = 0;
            childPid2 = 0;

            freeAllocatedHeapMemory(commandArray1);
            freeAllocatedHeapMemory(commandArray2);
        }
        else
        {
            //execute user command if no pipe symbol in user input
            executeRedirectionCommand(commandArray);
        }
    }

    freeAllocatedHeapMemory(commandArray);
}

/* Writes particular text to standard output.
 *
 * Exits penn-sh if the system call 'write' fails.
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

/* Writes particular text to standard error.
 *
 * Exits penn-sh if the system call 'write' fails.
 */
void writeToStderr(char *text)
{
    if (write(STDERR_FILENO, text, strlen(text)) == -1)
    {
        perror("Error in write to stderr");
        exit(EXIT_FAILURE);
    }
}

/* Reads input from standard input using 'read' system call.
 * You are not permitted to use other functions like 'fgets'.
 *
 * If there is an issue with read, it exits with failure.
 *
 * If the user enters Control+D without text from the keyboard,
 * penn-sh exits immediately.
 *
 * If the user enters text followed by Control+D,
 * penn-sh does not exit and does not report an error.
 *
 * Note specifically that Control+D represents End-Of-File (EOF).
 * This is not a character that can be read.  It just tells 'read' that
 * there is no more data to read from the keyboard.
 *
 * If user input is valid, it then terminates it with null terminator.
 *
 * It then initializes the tokenizer with user input 
 * and calls get_next_token in a loop to get individual tokens,
 * sotres each token in to a tokenList array and returns back to 
 * caller 'executeShell' function. 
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
    userInput[numBytes] = '\0';

    //parse user input to tokens and assign each token to a tokenList
    char *command = userInput;
    TOKENIZER *tokenizer;
    char *token;
    int tokCount = 0;
    char **tokenList = malloc(sizeof(char *) * (INPUT_SIZE));
    if (tokenList == NULL)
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

/*open the file stdoutFile for writing and redirect 
* standard output to this file.
* If any error in opening file, exit with failure.
*
* use dup2 to redirect standard output to this file.
* close the file descriptor after duplicating.
*/
void redirectionsSTDOUTtoFile(char *stdoutFile)
{
    int stdoutFd = open(stdoutFile, O_WRONLY | O_TRUNC | O_CREAT, 0644);
    if (stdoutFd < 0)
    {
        perror("Invalid standard input redirect");
        exit(EXIT_FAILURE);
    }
    if(dup2(stdoutFd, STDOUT_FILENO) == -1)
    {
        perror("Error in dup2");
        exit(EXIT_FAILURE);
    }   

    close(stdoutFd);
}

/*open the file stdinFile for reading and redirect 
* standard input to this file.
* If any error in opening file, exit with failure.
*
* use dup2 to redirect standard input to this file.
* close the file descriptor after duplicating.
*/
void redirectionsSTDINtoFile(char *stdinFile)
{
    int stdinFd = open(stdinFile, O_RDONLY);
    if (stdinFd < 0)
    {
        perror("Invalid standard input redirect");
        exit(EXIT_FAILURE);
    }
    if(dup2(stdinFd, STDIN_FILENO) == -1)
    {
        perror("Error in dup2");
        exit(EXIT_FAILURE);
    }

    close(stdinFd);
}

/*free up the heap memory allocated for individual tokens and token array
 */
void freeAllocatedHeapMemory(char **commandArray)
{
    for (int i = 0; commandArray[i] != NULL; i++)
    {
        free(commandArray[i]);
    }
    free(commandArray);
}

/* It will get user input as token array.
 * creates child process and exists with failure if any 
 * issue with child process creation.
 * ignores SIGINT signal.
 * 
 * checks for redirection symbols '>', '<' in user input.
 * if either of the redirection symbols found, it calls 
 * appropriate function 'redirectionsSTDINtoFile' for '<' 
 * and 'redirectionsSTDOUTtoFile' for '>' to redirect standard 
 * input/output to files.
 * 
 * It exists if there are multiple redirection symbols or if no file 
 * is specified after redirection symbol.
 * executes array of tokens using execvp system call.
 * exits if there is any error in execution of execvp.
 * free up the heap memory allocated for individual tokens in user input.
 * 
 * After child process finishes, parent process continues and sets childPid to 0.
*/
void executeRedirectionCommand(char **commandArray)
{
    int status;
    childPid = fork();

    if (childPid < 0)
    {
        perror("Error in creating child process");
        freeAllocatedHeapMemory(commandArray);
        exit(EXIT_FAILURE);
    }
    //child process
    if (childPid == 0)
    {
        signal(SIGINT, SIG_IGN);

        char *stdoutFile = NULL;
        char *stdinFile = NULL;
        int tokCount = 0;

        while (commandArray[tokCount] != NULL)
        {
            tokCount++;
        }

        for (int i = 0; i < tokCount; i++)
        {
            if (strcmp(commandArray[i], ">") == 0)
            {
                if (stdoutFile != NULL)
                {
                    writeToStderr("Invalid: Multiple standard output redirects\n");
                    exit(EXIT_FAILURE);
                }
                if (i + 1 < tokCount)
                {
                    stdoutFile = commandArray[i + 1];
                    commandArray[i] = NULL;
                    redirectionsSTDOUTtoFile(stdoutFile);
                }
                else
                {
                    writeToStderr("Invalid: No output file specified for redirection\n");
                    exit(EXIT_FAILURE);
                }
            }
            else if (strcmp(commandArray[i], "<") == 0)
            {
                if (stdinFile != NULL)
                {
                    writeToStderr("Invalid: Multiple standard input redirects or redirect in invalid location\n");
                    exit(EXIT_FAILURE);
                }
                if (i + 1 < tokCount)
                {
                    stdinFile = commandArray[i + 1];
                    commandArray[i] = NULL;
                    redirectionsSTDINtoFile(stdinFile);
                }
                else
                {
                    writeToStderr("Invalid: No input file specified for redirection\n");
                    exit(EXIT_FAILURE);
                }
            }
        }

        if (execvp(commandArray[0], commandArray) == -1)
        {
            perror("Error in execve");
            freeAllocatedHeapMemory(commandArray);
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
                freeAllocatedHeapMemory(commandArray);
                exit(EXIT_FAILURE);
            }
        } while (!WIFEXITED(status) && !WIFSIGNALED(status));
        childPid = 0;
    }
}

/* Create an array of user input tokens before pipe symbol
 * and returns back to caller function.
 */
char **createArrayOfTokensBeforePipe(char **commandArray)
{
    char **arrayBeforePipe = malloc(sizeof(char *) * (INPUT_SIZE));
    if (arrayBeforePipe == NULL)
    {
        perror("Error in malloc");
        exit(EXIT_FAILURE);
    }

    int i = 0;
    while (commandArray != NULL && strcmp(commandArray[i], "|") != 0)
    {
        arrayBeforePipe[i] = malloc(sizeof(char) * (strlen(commandArray[i]) + 1));
        strcpy(arrayBeforePipe[i], commandArray[i]); // assigning address
        i++;
    }

    arrayBeforePipe[i] = NULL;
    return arrayBeforePipe;
}

/* Create an array of user input tokens after pipe symbol
 * and returns back to caller function.
 */
char **createArrayOfTokensAfterPipe(char **commandArray)
{
    char **arrayAfterPipe = malloc(sizeof(char *) * INPUT_SIZE);
    bool pipeFound = false;
    int j = 0;

    for (int i = 0; commandArray[i] != NULL; i++)
    {
        if (pipeFound)
        {
            arrayAfterPipe[j] = malloc(sizeof(char) * (strlen(commandArray[i]) + 1));
            strcpy(arrayAfterPipe[j], commandArray[i]);
            j++;
        }
        if (strcmp(commandArray[i], "|") == 0)
        {
            pipeFound = true;
        }
    }
    arrayAfterPipe[j] = NULL;

    return arrayAfterPipe;
}

/* Gets user input (before pipe symbol) as array of tokens.
 * Allocates memory in heap for arguments to execute. 
 * checks for redirection symbol in user input.
 * If '>' symbol found, it exits with failure as its invalid
 * in pipe writer process.
 * If '<' symbol found, it checks for multiple '<' symbols or
 * if no file specified after '<' symbol and exits with failure.
 * If valid, it calls 'redirectionsSTDINtoFile' function to redirect
 * standard input to file.
 * It copies the valid tokens to args1 array to execute.
 * It returns args1 array to caller function.
 */
char **redirectionsPipeWriterProcess(char **commandArrayBeforePipe)
{
    int j = 0;
    char *stdinFile = NULL;
    // allocate memory for args1 array
    char **args1 = malloc(sizeof(char *) * INPUT_SIZE);
    if (args1 == NULL)
    {
        perror("Error in malloc");
        freeAllocatedHeapMemory(args1);
        exit(EXIT_FAILURE);
    }

    for (int i = 0; commandArrayBeforePipe[i] != NULL; i++)
    {
        if (strcmp(commandArrayBeforePipe[i], ">") == 0)
        {
            writeToStderr("Invalid redirection in pipe writer process\n");
            exit(EXIT_FAILURE);
        }
        else if (strcmp(commandArrayBeforePipe[i], "<") == 0)
        {
            if (stdinFile != NULL)
            {
                writeToStderr("Invalid: Multiple standard input redirects\n");
                freeAllocatedHeapMemory(args1);
                exit(EXIT_FAILURE);
            }
            if (commandArrayBeforePipe[i+1] == NULL)
            {
                writeToStderr("Invalid: No input file specified for redirection\n");
                freeAllocatedHeapMemory(args1);
                exit(EXIT_FAILURE);
            }
            stdinFile = commandArrayBeforePipe[i + 1];
            redirectionsSTDINtoFile(stdinFile);
            break;
        }
        else
        {
            //allocate memory for each token in args1 array
            args1[j] = malloc(sizeof(char) * (strlen(commandArrayBeforePipe[i]) + 1));
            if(args1[j] == NULL)
            {
                perror("Error in malloc");
                freeAllocatedHeapMemory(args1);
                exit(EXIT_FAILURE);
            }
            strcpy(args1[j], commandArrayBeforePipe[i]);
            j++;
        }
    }
    args1[j] = NULL;

    return args1;
}

/* Gets user input (after pipe symbol) as array of tokens.
 * Allocates memory in heap for arguments to execute. 
 * checks for redirection symbol in user input.
 * If '<' symbol found, it exits with failure as its invalid
 * in pipe reader process.
 * If '>' symbol found, it checks for multiple '>' symbols or
 * if no file specified after '>' symbol and exits with failure.
 * If valid, it calls 'redirectionsSTDOUTtoFile' function to redirect
 * standard output to file.
 * It copies the valid tokens to args2 array to execute.
 * It returns args2 array to caller function.
 */
char **redirectionsPipeReaderProcess(char **commandArrayAfterPipe)
{
    int j = 0;
    char *stdoutFile = NULL;
    //allocate memory for args2 array
    char **args2 = malloc(sizeof(char *) * INPUT_SIZE);
    if (args2 == NULL)
    {
        perror("Error in malloc");
        free(args2);
        exit(EXIT_FAILURE);
    }

    for (int i = 0; commandArrayAfterPipe[i] != NULL; i++)
    {
        if (strcmp(commandArrayAfterPipe[i], "<") == 0)
        {
            writeToStderr("Invalid redirection in pipe reader process\n");
            exit(EXIT_FAILURE);
        }
        else if (strcmp(commandArrayAfterPipe[i], ">") == 0)
        {
            if (stdoutFile != NULL)
            {
                writeToStderr("Invalid: Multiple standard input redirects\n");
                freeAllocatedHeapMemory(args2);
                exit(EXIT_FAILURE);
            }
            if (commandArrayAfterPipe[i+1] == NULL)
            {
                writeToStderr("Invalid: No input file specified for redirection\n");
                freeAllocatedHeapMemory(args2);
                exit(EXIT_FAILURE);
            }
            stdoutFile = commandArrayAfterPipe[i + 1];
            redirectionsSTDOUTtoFile(stdoutFile);
            break;
        }
        else
        {
            //allocate memory for each token in args2 array
            args2[j] = malloc(sizeof(char) * (strlen(commandArrayAfterPipe[i]) + 1));
            if(args2[j] == NULL)
            {
                perror("Error in malloc");
                freeAllocatedHeapMemory(args2);
                exit(EXIT_FAILURE);
            }
            strcpy(args2[j], commandArrayAfterPipe[i]);
            j++;
        }
    }
    args2[j] = NULL;

    return args2;
}