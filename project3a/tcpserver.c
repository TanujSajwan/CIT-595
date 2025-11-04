#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <sys/socket.h>
#include <arpa/inet.h>

#define MAX_PENDING 1
#define BUFFER_SIZE 20

int main(int argc, char *argv[])
{
    int port = atoi(argv[1]);
    char *hostAddr = "127.0.0.1";

    // Initialize - Socket Creation, bind, listen
    int serverFd;
    if ((serverFd = socket(PF_INET, SOCK_STREAM, 0)) < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // configure server address
    struct sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET; // why AF_INET used in sample if both are same?
    serverAddr.sin_addr.s_addr = inet_addr(hostAddr);
    serverAddr.sin_port = htons(port);
    memset(serverAddr.sin_zero, '\0', sizeof(serverAddr.sin_zero)); // what its use?

    if ((bind(serverFd, (struct sockaddr *)&serverAddr, sizeof(serverAddr))) < 0)
    {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    listen(serverFd, MAX_PENDING);

    // Establish connection - accept
    int new_socket;
    socklen_t socketLen = sizeof(serverAddr);

    while (1)
    {
        if ((new_socket = accept(serverFd, (struct sockaddr *)&serverAddr, &socketLen)) < 0)
        {
            perror("Accept failed");
            exit(EXIT_FAILURE);
        }

        //Data Transfer between server and client - recv, send
        char buffer[BUFFER_SIZE];

        //print "HELLO X" received from client
        if ((recv(new_socket, buffer, sizeof(buffer), 0)) < 0)
        {
            perror("Receive failed");
            close(new_socket);
            exit(EXIT_FAILURE);
        }
        printf("%s\n", buffer);
        fflush(stdout);

        //prepare "HELLO Y" and send to client
        int num;
        sscanf(buffer, "HELLO %d", &num);
        num++;
        snprintf(buffer, BUFFER_SIZE, "HELLO %d", num);
        if ((send(new_socket, buffer, strlen(buffer), 0)) < 0)
        {
            perror("Send failed");
            close(new_socket);
            exit(EXIT_FAILURE);
        }
        int nextsequence = num + 1;
        
        //Validate received sequence number and print "HELLO Z"
        if ((recv(new_socket, buffer, sizeof(buffer), 0)) < 0)
        {
            perror("Receive failed");
            close(new_socket);
            exit(EXIT_FAILURE);
        }
        sscanf(buffer, "HELLO %d", &num);

        if (num != nextsequence)
        {
            printf("ERROR: wrong sequence number");
            close(new_socket);
            exit(EXIT_FAILURE);
        }
        printf("%s\n", buffer);
        fflush(stdout);

        close(new_socket);
    }

    close(serverFd);
    return EXIT_SUCCESS;
}