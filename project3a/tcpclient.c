#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <sys/socket.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 20

int main(int argc, char *argv[])
{
    char *hostAddr = argv[1];
    int port = atoi(argv[2]);
    int number = atoi(argv[3]);

    // socket creation
    int clientFd;
    if ((clientFd = socket(PF_INET, SOCK_STREAM, 0)) < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // configure server address
    struct sockaddr_in serverAddr;

    serverAddr.sin_family = PF_INET; // why AF_INET used in sample if both are same?
    serverAddr.sin_addr.s_addr = inet_addr(hostAddr);
    serverAddr.sin_port = htons(port);
    memset(serverAddr.sin_zero, '\0', sizeof(serverAddr.sin_zero)); // what its use?

    // connect to server
    if ((connect(clientFd, (struct sockaddr *)&serverAddr, sizeof(serverAddr))) < 0)
    {
        perror("Connection to server failed");
        close(clientFd);
        exit(EXIT_FAILURE);
    }

    //prepare "HELLO X" and send to server
    char buffer[BUFFER_SIZE];
    snprintf(buffer, BUFFER_SIZE, "HELLO %d", number);
    int len = strlen(buffer);
    if ((send(clientFd, buffer, len, 0)) < 0)
    {
        perror("Send failed");
        close(clientFd);
        exit(EXIT_FAILURE);
    }

    //Validate received sequence number and print "HELLO Y"
    memset(buffer, 0, sizeof(buffer));
    if ((recv(clientFd, buffer, sizeof(buffer), 0)) < 0)
    {
        perror("Receive failed");
        close(clientFd);
        exit(EXIT_FAILURE);
    }

    int num;
    sscanf(buffer, "HELLO %d", &num);
    if (num != number + 1)
    {
        printf("ERROR: wrong sequence number");
        close(clientFd);
        exit(EXIT_FAILURE);
    }
    printf("%s\n", buffer);
    fflush(stdout);

    //prepare "HELLO Z" and send to server
    num++;
    snprintf(buffer, BUFFER_SIZE, "HELLO %d", num);
    send(clientFd, buffer, strlen(buffer), 0);

    close(clientFd);
    return EXIT_SUCCESS;
}