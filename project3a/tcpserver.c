#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <sys/socket.h>
#include <arpa/inet.h>

#define MAX_PENDING 1
#define BUFFER_SIZE 32

int main(int argc, char *argv[])
{
    // Initialize - Socket Creation, configure server address, bind, listen
    int port = atoi(argv[1]);
    int serverSocket, clientSocket;
    struct sockaddr_in serverAddr, clientAddr;
    socklen_t clientAddrLen = sizeof(clientAddr);
    char buffer[BUFFER_SIZE];

    if ((serverSocket = socket(PF_INET, SOCK_STREAM, 0)) < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    serverAddr.sin_port = htons(port);

    if ((bind(serverSocket, (struct sockaddr *)&serverAddr, sizeof(serverAddr))) < 0)
    {
        perror("Bind failed");
        close(serverSocket);
        exit(EXIT_FAILURE);
    }

    if (listen(serverSocket, MAX_PENDING) < 0)
    {
        perror("Listen failed");
        close(serverSocket);
        exit(EXIT_FAILURE);
    }

    while (1)
    {
        if ((clientSocket = accept(serverSocket, (struct sockaddr *)&clientAddr, &clientAddrLen)) < 0)
        {
            perror("Accept failed");
            exit(EXIT_FAILURE);
        }

        // Data Transfer between server and client - recv, send
        int num = 0;
        int readByte = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

        // print "HELLO X" received from client
        if (readByte > 0)
        {
            buffer[readByte] = '\0';
            fputs(buffer, stdout);
            fputc('\n', stdout);
            fflush(stdout);

            //prepare "HELLO Y" and send to client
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

        int nextNum = 0;
        // Validate received sequence number and print "HELLO Z"
        readByte = recv(clientSocket, buffer, sizeof(buffer), 0);
        if (readByte > 0)
        {
            buffer[readByte] = '\0';
            sscanf(buffer, "HELLO %d", &nextNum);
            if (num + 1 != nextNum)
            {
                printf("ERROR: wrong sequence number\n");
                //close(clientSocket);
                //exit(EXIT_FAILURE);
            }
            fputs(buffer, stdout);
            fputc('\n', stdout);
            fflush(stdout);
        }

        close(clientSocket);
    }

    close(serverSocket);
    return EXIT_SUCCESS;
}