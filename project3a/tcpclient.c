#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>


#include <sys/socket.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 10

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
    memset(serverAddr.sin_zero, '\0', sizeof(serverAddr.sin_zero)); // what its use?
    serverAddr.sin_family = PF_INET; // why AF_INET used in sample if both are same?
    serverAddr.sin_addr.s_addr = inet_addr(hostAddr);
    serverAddr.sin_port = htons(port);    

    // connect to server
    if ((connect(clientFd, (struct sockaddr *)&serverAddr, sizeof(serverAddr))) < 0)
    {
        perror("Connection to server failed");
        close(clientFd);
        exit(EXIT_FAILURE);
    }
    printf("Connected to server %s:%d\n", hostAddr, port);
    fflush(stdout);

    // prepare "HELLO argv[3]" message
    char buffer[BUFFER_SIZE];
    snprintf(buffer, BUFFER_SIZE, "HELLO %d", number);
    int len = strlen(buffer) + 1;

    //send "HELLO 10" to server
    if((send(clientFd, buffer, len, 0)) < 0)
    {
        perror("Send failed");
        close(clientFd);
        exit(EXIT_FAILURE);
    }
    printf("Sent message: %s\n", buffer);
    fflush(stdout);

    close(clientFd);
    return EXIT_SUCCESS;
}