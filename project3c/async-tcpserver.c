#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

#include <sys/socket.h>
#include <arpa/inet.h>
#include<sys/select.h>

#define MAX_CLIENTS 100
#define BUFFER_SIZE 32

int handle_first_shake(int clientSocket);
void handle_second_shake(int clientSocket, int num);

/*
* This is a simple TCP server program that takes a port number as a command-line argument.
* It then creates a TCP socket using socket function.
* Configures the server address structure.
* Binds the socket to the loopback port using bind function.
* Starts listening for incoming connections using listen function.
* Accepts a client connection using accept function.
* Then does 3 way handshake with the client by receiving and sending messages.
* Finally, it closes the client and server sockets.
*/
int main(int argc, char *argv[])
{
    // Initialize
    int port = atoi(argv[1]);
    int serverSocket;
    struct sockaddr_in serverAddr, clientAddr;
    socklen_t clientAddrLen = sizeof(clientAddr);
    
    //Create and initialize FD set to track all file descriptors and to track those are ready to read.
    fd_set allFds;
    fd_set readFds;
    FD_ZERO(&allFds);
    FD_ZERO(&readFds);

    //struct to track the state of a client
    struct clientState {
        int socket; // client socket descriptor
        int step; // 0: waiting for HELLO X, 1: waiting for HELLO Z
        int num;  // sequence number
    };


    //Array to track all client states
    struct clientState clients[MAX_CLIENTS];
    
    //initialize with deafult state
    for (int i = 0; i < MAX_CLIENTS; i++) {
        clients[i].socket = -1; // -1 indicates available slot
        clients[i].step = 0;
        clients[i].num = 0;
    }

    // Socket creation
    if ((serverSocket = socket(PF_INET, SOCK_STREAM, 0)) < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // Set server socket to non-blocking mode
    int flags = fcntl(serverSocket, F_GETFL, 0);
    fcntl(serverSocket, F_SETFL, flags | O_NONBLOCK);

    // Configure server address
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    serverAddr.sin_port = htons(port);

    // Bind server socket
    if ((bind(serverSocket, (struct sockaddr *)&serverAddr, sizeof(serverAddr))) < 0)
    {
        perror("Bind failed");
        close(serverSocket);
        exit(EXIT_FAILURE);
    }

    // Listen for incoming connections
    if (listen(serverSocket, MAX_CLIENTS) < 0)
    {
        perror("Listen failed");
        close(serverSocket);
        exit(EXIT_FAILURE);
    }

    //No clients connected at this point so add listening serverSocket to allFds set
    int HighestFD = serverSocket;
    FD_SET(serverSocket, &allFds);

    while (1)
    {

        //Copy allFds to readFds before calling select
        readFds = allFds;

        int readyFdCount = select(HighestFD + 1, &readFds, NULL, NULL, NULL);
        if (readyFdCount < 0)
        {
            perror("Select failed");
            continue; // On error, continue to next iteration
        }

        // Accept client connection
        int clientFd;
        if ((clientFd = accept(serverSocket, (struct sockaddr *)&clientAddr, &clientAddrLen)) < 0)
        {
            perror("Accept failed");
            exit(EXIT_FAILURE);
        }

        //Add clietnt socket to allFds set and update HighestFD
        FD_SET(clientFd, &allFds);
        if (clientFd > HighestFD) {
            HighestFD = clientFd;
        }

        clients[clientFd].socket = clientFd;
        clients[clientFd].step = 0;
        clients[clientFd].num = 0;


        //Handle "HELLO X" and "HELLO Y"
        int num = handle_first_shake(clientFd);

        //Handle "HELLO Z"
        handle_second_shake(clientFd, num);       

        close(clientFd);
    }

    close(serverSocket);
    return EXIT_SUCCESS;
}


int handle_first_shake(int clientFd)
{
    int num = 0;
    char buffer[BUFFER_SIZE];

    int readByte = recv(clientFd, buffer, sizeof(buffer) - 1, 0);

    // print "HELLO X" received from client
    if (readByte > 0)
    {
        buffer[readByte] = '\0';
        fputs(buffer, stdout);
        fputc('\n', stdout);
        fflush(stdout);

        // prepare "HELLO Y" and send to client
        sscanf(buffer, "HELLO %d", &num);
        num++;
        memset(buffer, 0, sizeof(buffer));
        snprintf(buffer, sizeof(buffer), "HELLO %d", num);
        if ((send(clientFd, buffer, strlen(buffer), 0)) < 0)
        {
            perror("Send failed");
            close(clientFd);
            exit(EXIT_FAILURE);
        }
    }

    return num;
}

void handle_second_shake(int clientFd, int num)
{
    int nextNum = 0;
    char buffer[BUFFER_SIZE];

    // Validate received sequence number and print "HELLO Z"
    int readByte = recv(clientFd, buffer, sizeof(buffer), 0);
    if (readByte > 0)
    {
        buffer[readByte] = '\0';
        sscanf(buffer, "HELLO %d", &nextNum);
        if (num + 1 != nextNum)
        {
            printf("ERROR: wrong sequence number\n");
        }
        fputs(buffer, stdout);
        fputc('\n', stdout);
        fflush(stdout);
    }
}