#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <sys/socket.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 32


/*
* This is a simple TCP client program that takes the server's IP address, port number, 
* and a sequence number as command-line arguments.
* It creates a TCP socket using socket function.
* Configures the server address structure.
* Connects to the server using connect function.
* Then does 3 way handshake with the server by sending and receiving messages.
* Finally, it closes the client socket.
*/
int main(int argc, char *argv[])
{
    char *hostAddr = argv[1];
    int port = atoi(argv[2]);
    int number = atoi(argv[3]);
    int clientSocket;
    struct sockaddr_in serverAddr;
    char buffer[BUFFER_SIZE];
    int nextNumber = 0;

    // socket creation
    if ((clientSocket = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // configure server address
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = inet_addr(hostAddr);
    serverAddr.sin_port = htons(port);

    // connect to server
    if ((connect(clientSocket, (struct sockaddr *)&serverAddr, sizeof(serverAddr))) < 0)
    {
        perror("Connection to server failed");
        close(clientSocket);
        exit(EXIT_FAILURE);
    }

    // prepare "HELLO X" and send to server
    snprintf(buffer, sizeof(buffer), "HELLO %d", number);
    if ((send(clientSocket, buffer, strlen(buffer), 0)) < 0)
    {
        perror("Send failed");
        close(clientSocket);
        exit(EXIT_FAILURE);
    }

    // Validate received sequence number and print "HELLO Y"
    int readByte = recv(clientSocket, buffer, sizeof(buffer), 0);
    if (readByte > 0)
    {
        buffer[readByte] = '\0';
    }
    
    sscanf(buffer, "HELLO %d", &nextNumber);
    if (nextNumber != number + 1)
    {
        printf("ERROR: wrong sequence number\n");
        close(clientSocket);
    }

    fputs(buffer, stdout);
    fputc('\n', stdout);
    fflush(stdout);

    // prepare "HELLO Z" and send to server
    nextNumber++;
    memset(buffer, 0, sizeof(buffer));
    snprintf(buffer, sizeof(buffer), "HELLO %d", nextNumber);    
    send(clientSocket, buffer, strlen(buffer), 0);

    close(clientSocket);
    return EXIT_SUCCESS;
}