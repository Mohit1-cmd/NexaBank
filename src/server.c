#include "server.h"
#include "router.h"
#include "protocol.h"
#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include <sys/wait.h>

void sigchld_handler(int sig) {
    (void)sig; 
    // Reap all dead child processes
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

int start_server(int port) {
    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len;
    pid_t child_pid;
    
    // Create socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket creation failed");
        return -1;
    }
    
    // Set socket options to reuse address
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt failed");
        close(server_fd);
        return -1;
    }
    
    // Setup server address structure
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);
    
    // Bind socket
    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        close(server_fd);
        return -1;
    }
    
    // Listen for connections
    if (listen(server_fd, MAX_CLIENTS) < 0) {
        perror("listen failed");
        close(server_fd);
        return -1;
    }
    
    printf("[NexaBank] Server listening on port %d\n", port);
    printf("[NexaBank] Awaiting client connections...\n\n");
    
    // Setup signal handler for child processes
    signal(SIGCHLD, sigchld_handler);
    

    while (1) {
        client_len = sizeof(client_addr);
        client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        
        if (client_fd < 0) {
            perror("accept failed");
            continue;
        }
        
        char *client_ip = inet_ntoa(client_addr.sin_addr);
        printf("New connection from %s:%d\n", client_ip, ntohs(client_addr.sin_port));
        
        // Fork child process to handle client
        child_pid = fork();
        
        if (child_pid == 0) {
            // Child process
            close(server_fd); // Close listening socket in child
            handle_client(client_fd, client_ip);
            close(client_fd);
            exit(0);
        } else if (child_pid > 0) {
            // Parent process
            close(client_fd); // Parent doesn't need this
        } else {
            perror("fork failed");
            close(client_fd);
        }
    }
    
    close(server_fd);
    return 0;
}

void handle_client(int client_fd, const char *client_ip) {
    Message msg;
    Response resp;
    
    printf("[%d] Client handler started for %s\n", getpid(), client_ip);
    
    while (1) {
        memset(&msg, 0, sizeof(Message));
        memset(&resp, 0, sizeof(Response));
        
        // Receive message from client
        if (receive_message(client_fd, &msg) < 0) {
            printf("[%d] Client disconnected\n", getpid());
            break;
        }
        
        printf("[%d] Received message type: %d from user: %d\n", 
               getpid(), msg.type, msg.user_id);
        
        // Route message and generate response
        route_message(&msg, &resp, client_fd);
        
        // Send response back to client
        if (send_response(client_fd, &resp) < 0) {
            printf("[%d] Failed to send response\n", getpid());
            break;
        }
        
        // Check if client logged out
        if (msg.type == MSG_LOGOUT) {
            printf("[%d] Client logged out\n", getpid());
            break;
        }
    }
}
