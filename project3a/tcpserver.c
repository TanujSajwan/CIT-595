#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <sys/socket.h>
#include <arpa/inet.h>

#define MAX_PENDING 1
#define BUFFER_SIZE 10

int main(int argc, char *argv[])
{
    int port = atoi(argv[1]);
    char *hostAddr = "127.0.0.1";

    //Initialize - Socket Creation, bind, listen
    int serverFd;
    if((serverFd = socket(PF_INET, SOCK_STREAM,0)) <0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    //configure server address
    struct sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET; //why AF_INET used in sample if both are same?
    serverAddr.sin_addr.s_addr = inet_addr(hostAddr);
    serverAddr.sin_port = htons(port);
    memset(serverAddr.sin_zero, '\0', sizeof(serverAddr.sin_zero)); //what its use?

    if((bind(serverFd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)))<0)
    {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    listen(serverFd, MAX_PENDING);

    //Establish connection - accept
    int new_socket;
    socklen_t socketLen = sizeof(serverAddr);

    while(1)
    {
        if((new_socket = accept(serverFd,(struct sockaddr *)&serverAddr, &socketLen)) <0)
        {
            perror("Accept failed");
            exit(EXIT_FAILURE);
        }

        //Data Transfer between server and client - recv, send
        char buffer[BUFFER_SIZE];
        
        while(recv(new_socket, buffer, sizeof(buffer), 0))
        {
            int num; 
            
            //print "HELLO X"
            fputs(buffer, stdout);
            fflush(stdout);

            // prepare "HELLO Y"
            sscanf(buffer, "HELLO %d", &num);
            num++;
            snprintf(buffer, BUFFER_SIZE, "HELLO %d", num);
            send(new_socket,buffer,strlen(buffer),0);
            printf("\n");
            fflush(stdout);

            //TODO: The server has one final check to do: ensure the HELLO Z message has the expected sequence number.
            sscanf(buffer, "HELLO %d", &num);
            printf("Checking sequence number: %d\n", num);
            
            if(num != num+1)   
            {
                perror("ERROR: wrong sequence number");
                close(new_socket);
                exit(EXIT_FAILURE);
            }
        }

        close(new_socket);
    }

    close(serverFd);
    return EXIT_SUCCESS;
}