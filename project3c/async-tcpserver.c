#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/select.h>

#define MAX_CLIENTS 100 //Maximum number of clients
#define BUFFER_SIZE 32

int handleFirstShake(int clientFd, int *step, int *num);
int handleSecondShake(int clientFd, int num);

/* It is an asynchronous TCP server that handles multiple clients concurrently.
 * Creates a non-blocking server socket, binds it to the loopback address and specified port,
 * and listens for incoming connections. 
 * Creates client state structure to track each client's progress.
 * Creates clients array to track all client states.
 * Uses allFds sets to monitor multiple file descriptors including server socket.
 * Uses readFds set to track file descriptors ready for reading using select system call.
 * Scans all file descriptors to check if it's server socket or client socket.
 * If server socket is ready, accepts new client connections and adds them to allFds set.
 * If client socket is ready, processes client messages based on their current state.
 * Handles first handshake and sets client state.
 * Handles second handshake, closes client socket, and resets client state.
 * Continuously monitors and processes client connections. 
 */
int main(int argc, char *argv[])
{
    int port = atoi(argv[1]);
    int serverSocket;
    struct sockaddr_in serverAddr;

    //Socket creation
    if ((serverSocket = socket(PF_INET, SOCK_STREAM, 0)) < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    //Set server socket to non-blocking mode
    int flags = fcntl(serverSocket, F_GETFL, 0);
    fcntl(serverSocket, F_SETFL, flags | O_NONBLOCK);

    //Configure server address
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    serverAddr.sin_port = htons(port);

    //Bind server socket
    if ((bind(serverSocket, (struct sockaddr *)&serverAddr, sizeof(serverAddr))) < 0)
    {
        perror("Bind failed");
        close(serverSocket);
        exit(EXIT_FAILURE);
    }

    //Listen for incoming client connections
    if (listen(serverSocket, MAX_CLIENTS) < 0)
    {
        perror("Listen failed");
        close(serverSocket);
        exit(EXIT_FAILURE);
    }

    //Struct to track the state of a client
    struct clientState
    {
        int socket; //Client socket descriptor
        int step;   //0: waiting for HELLO X, 1: waiting for HELLO Z
        int num;    //Sequence number
    };

    //Array to track all client states
    struct clientState clients[MAX_CLIENTS];

    //Initialize all clients state with deafult state
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        clients[i].socket = -1; //-1 indicates available slot
        clients[i].step = 0;
        clients[i].num = 0;
    }

    //Create and initialize FD set to track all file descriptors and to track those are ready to read.
    fd_set allFds;
    fd_set readFds;
    FD_ZERO(&allFds);
    FD_ZERO(&readFds);

    //No clients connected at this point so add listening serverSocket to allFds set
    FD_SET(serverSocket, &allFds);
    int HighestFd = serverSocket;

    while (1)
    {
        //Copy allFds to readFds before calling select
        readFds = allFds;

        int readyFdCount = select(HighestFd + 1, &readFds, NULL, NULL, NULL);
        if (readyFdCount < 0)
        {
            perror("Select failed");
            continue; //continue to next iteration
        }

        //Scan all FDs to check if its listening socket or client socket
        for (int fd = 0; fd <= HighestFd; fd++)
        {
            if (!FD_ISSET(fd, &readFds))
                continue; //This fd is not ready to read, skip it

            //Check if it's the server socket
            if (fd == serverSocket)
            {
                while (1)
                {
                    struct sockaddr_in clientAddr;
                    socklen_t clientAddrLen = sizeof(clientAddr);

                    //Accept client connection
                    int clientFd = accept(serverSocket, (struct sockaddr *)&clientAddr, &clientAddrLen);
                    if (clientFd < 0)
                    {
                        break; //No more pending connections
                    }

                    //Add new client socket to allFds set and update HighestFd
                    FD_SET(clientFd, &allFds);
                    if (clientFd > HighestFd)
                    {
                        HighestFd = clientFd;
                    }

                    clients[clientFd].socket = clientFd;
                    clients[clientFd].step = 0;
                    clients[clientFd].num = -1;
                }
                continue; //move to next fd
            }

            //Invalid client socket, skip it
            if (clients[fd].socket == -1)
            {
                continue;
            }

            if (clients[fd].step == 0)
            {
                // Handle "HELLO X" and send "HELLO Y"
                int step = clients[fd].step;
                int num = clients[fd].num;
                if (handleFirstShake(fd, &step, &num) < 0)
                {
                    //error occurred: remove client scoket, close it and reset client state
                    FD_CLR(fd, &allFds);
                    close(fd);
                    clients[fd].socket = -1;
                    clients[fd].step = 0;
                    clients[fd].num = -1;
                }
                else
                {
                    //update client state
                    clients[fd].step = step;
                    clients[fd].num = num;
                }
            }
            else if (clients[fd].step == 1)
            {
                // Handle "HELLO Z"
                int num = clients[fd].num;
                if (handleSecondShake(fd, num) < 0)
                {
                    //error occurred: close client socket and remove from allFds set
                    FD_CLR(fd, &allFds);
                    close(fd);
                }
                //remove client scoket, close it and reset client state
                FD_CLR(fd, &allFds);
                close(fd);
                clients[fd].socket = -1;
                clients[fd].step = 0;
                clients[fd].num = -1;
            }
        }
    }

    close(serverSocket);
    return EXIT_SUCCESS;
}


/* Handles the first handshake with the client.
 * Receives "HELLO X" from the client, prints it, increments X to Y,
 * sends "HELLO Y" back to the client and updates the client's state.
 */
int handleFirstShake(int clientFd, int *step, int *num)
{
    int number = 0;
    char buffer[BUFFER_SIZE];

    int readByte = recv(clientFd, buffer, sizeof(buffer) - 1, 0);

    //Print "HELLO X" received from client
    if (readByte < 0)
    {
        perror("Receive failed");
        close(clientFd);
        exit(EXIT_FAILURE);
    }
    buffer[readByte] = '\0';
    fputs(buffer, stdout);
    fputc('\n', stdout);
    fflush(stdout);

    //Prepare "HELLO Y" and send to client
    sscanf(buffer, "HELLO %d", &number);
    number++;
    memset(buffer, 0, sizeof(buffer));
    snprintf(buffer, sizeof(buffer), "HELLO %d", number);
    if ((send(clientFd, buffer, strlen(buffer), 0)) < 0)
    {
        perror("Send failed");
        close(clientFd);
        exit(EXIT_FAILURE);
    }

    *step = 1;
    *num = number;

    return EXIT_SUCCESS;
}

/* Handles the second handshake with the client.
 * Receives "HELLO Z" from the client, validates Z against expected value,
 * prints "HELLO Z".
 */
int handleSecondShake(int clientFd, int num)
{
    int nextNum = 0;
    char buffer[BUFFER_SIZE];

    //Validate received sequence number and print "HELLO Z"
    int readByte = recv(clientFd, buffer, sizeof(buffer), 0);
    if (readByte < 0)
    {
        perror("Receive failed");
        close(clientFd);
        exit(EXIT_FAILURE);
    }

    buffer[readByte] = '\0';
    sscanf(buffer, "HELLO %d", &nextNum);
    if (num + 1 != nextNum)
    {
        printf("ERROR: wrong sequence number\n");
    }
    fputs(buffer, stdout);
    fputc('\n', stdout);
    fflush(stdout);

    return EXIT_SUCCESS;
}