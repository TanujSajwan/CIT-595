#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <sys/socket.h>
#include <arpa/inet.h>

#define MAX_PENDING 1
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

    // Socket creation
    if ((serverSocket = socket(PF_INET, SOCK_STREAM, 0)) < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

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
    if (listen(serverSocket, MAX_PENDING) < 0)
    {
        perror("Listen failed");
        close(serverSocket);
        exit(EXIT_FAILURE);
    }

    while (1)
    {
        // Accept client connection
        int clientSocket;
        if ((clientSocket = accept(serverSocket, (struct sockaddr *)&clientAddr, &clientAddrLen)) < 0)
        {
            perror("Accept failed");
            exit(EXIT_FAILURE);
        }

        //Handle "HELLO X" and "HELLO Y"
        int num = handle_first_shake(clientSocket);

        //Handle "HELLO Z"
        handle_second_shake(clientSocket, num);       

        close(clientSocket);
    }

    close(serverSocket);
    return EXIT_SUCCESS;
}


int handle_first_shake(int clientSocket)
{
    int num = 0;
    char buffer[BUFFER_SIZE];

    int readByte = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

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
        if ((send(clientSocket, buffer, strlen(buffer), 0)) < 0)
        {
            perror("Send failed");
            close(clientSocket);
            exit(EXIT_FAILURE);
        }
    }

    return num;
}

void handle_second_shake(int clientSocket, int num)
{
    int nextNum = 0;
    char buffer[BUFFER_SIZE];

    // Validate received sequence number and print "HELLO Z"
    int readByte = recv(clientSocket, buffer, sizeof(buffer), 0);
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