#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>

int main() {
    //--- 1. Variable and Structure Declarations ---
    
    // Initialize sockfd with -1. 
    // EXPLANATION: -1 indicates that we don't have a valid communication channel yet.
    // If it remains -1 or we receive -1 from the socket function, we know we have an error.
    int sockfd = -1; 
    
    struct sockaddr_in serv_addr; // Structure where we will store the server's IP and Port
    struct hostent *server;       // Structure where we receive the DNS response (the real IP)
    
    char *nume_server = "www.yahoo.com";
    int port = 80;    // Port 80 is the standard entry door for Web servers
    
    int optiune;      // Variable for menu navigation
    int conectat = 0; // State variable: 0 = Disconnected, 1 = Connected

    //--- 2. DNS Resolution ---
    // The gethostbyname function asks the DNS server for the IP of "www.yahoo.com"
    server = gethostbyname(nume_server);
    if (server == NULL) {
        fprintf(stderr, "Error: Cannot find host %s\n", nume_server);
        return 1;
    }

    // Prepare the connection data structure (clear it of memory garbage)
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;           // Specify that we are using IPv4 addresses

    // Copy the IP address received from DNS into our connection structure
    bcopy((char *)server->h_addr, (char *)&serv_addr.sin_addr.s_addr, server->h_length);
    
    // htons converts the port number into a standard network byte order
    // (bit reversal necessary for compatibility between different computer architectures)
    serv_addr.sin_port = htons(port);
    
    printf("Found IP address for %s is %s\n", nume_server, inet_ntoa(serv_addr.sin_addr));

    //--- 3. Main Loop (Interactive Menu) ---
    while(1) {
        printf("\n--------------------------------\n");
        printf("1. Connect to server\n");
        printf("2. Disconnect from server\n");
        printf("3. Run command GET / HTTP/1.0\n");
        printf("4. Exit application\n");
        printf("--------------------------------\n");
        printf("Enter your choice: ");
        
        if (scanf("%d", &optiune) != 1) {
            while(getchar() != '\n'); // Clear keyboard buffer in case of input error
            optiune = 0;
        }

        switch (optiune) {
            //================= CASE 1: CREATE SOCKET AND CONNECT =================
            case 1: 
                if (conectat == 1) {
                    printf("You are already connected to the server!\n");
                } else {
                    // Step 1: Create Socket
                    // Request a descriptor for TCP communication from the operating system
                    sockfd = socket(AF_INET, SOCK_STREAM, 0);
                    if (sockfd < 0) {
                        perror("Error creating socket");
                        break;
                    }
                    
                    // Step 2: Connect
                    // The connect function initiates the physical link with the server.
                    // Here we check if the server is active and accepts the connection.
                    if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
                        perror("Error on connect");
                        close(sockfd);
                    } else {
                        printf("Successfully connected to %s\n", nume_server);
                        conectat = 1; // Update the state variable to "Connected"
                    }
                }
                break;

            //================= CASE 2: CLOSE CONNECTION =================
            case 2: 
                if (conectat == 0) {
                    printf("Error: You are not connected to the server\n");
                } else {
                    close(sockfd);    // Close the socket descriptor and interrupt the communication channel
                    conectat = 0;     // Mark the state variable as "Disconnected"
                    printf("Disconnected from the server.\n");
                }
                break;

            //================= CASE 3: HTTP REQUEST (GET) =================
            case 3: 
                if (conectat == 0) {
                    printf("Error: You must connect to the server first\n");
                } else {
                    // Prepare the standard message requesting the main page "/"
                    // Specify to the server that we are speaking the HTTP protocol version 1.0
                    char *msg = "GET / HTTP/1.0\r\n\r\n";
                    int len = strlen(msg);
                    
                    // Send the command to the server via socket
                    if (send(sockfd, msg, len, 0) < 0) {
                        perror("Error on send");
                    } else {
                        printf("Request sent. Waiting for response...\n\n");
                        
                        // Open file to save what we receive from the server
                        FILE *fp;
                        fp = fopen("index.html", "w"); 
                        if (fp == NULL) {
                            perror("Cannot create index.html file");
                        }

                        //--- DATA RECEPTION LOGIC (recv) ---
                        char buf[6000];
                        int n; 

                        // We use a while loop because the webpage comes in multiple pieces (packets).
                        // RECV EXPLANATION (variable n):
                        // n > 0 : Successfully received n bytes of data.
                        // n == 0: The server finished sending and closed the connection (Stop).
                        // n < 0 : An unexpected read error occurred.
                        while ((n = recv(sockfd, buf, sizeof(buf) - 1, 0)) > 0) {
                            
                            // Manually add the NULL terminator (\0) because recv only returns the raw data stream.
                            // Without this terminator, printf wouldn't know where the string ends and would continue reading
                            // erroneously into adjacent memory (buffer overrun), displaying corrupted data.
                            buf[n] = '\0'; 
                            
                            // Display on screen
                            printf("%s", buf);
                            
                            // Write to local file
                            if (fp != NULL) {
                                fprintf(fp, "%s", buf);
                            }

                            memset(buf, 0, sizeof(buf)); // Clear the buffer for the next piece
                        }
                        
                        if (fp != NULL) {
                            fclose(fp);
                            printf("\n\nThe index.html file was saved locally.\n");
                        }

                        // Final check: why did the loop stop?
                        if (n < 0) {
                            perror("\nRead error"); // Stopped due to an error
                        } else {
                            printf("\n\nTransfer complete.\n"); // Stopped normally (n=0)
                        }
                    }

                    // In this protocol (HTTP/1.0), the server does not remember the user.
                    // After sending the requested file, the server automatically cuts the connection.
                    close(sockfd); // Free the descriptor to avoid wasting resources
                    conectat = 0; 
                }
                break;

            //================= CASE 4: EXIT =================
            case 4: 
                printf("Application closed\n");
                if (conectat == 1) {
                    // Close the socket to free operating system resources
                    // and avoid leaving dangling connections on the network
                    close(sockfd); 
                }
                return 0;

            default:
                printf("Invalid option. Choose between 1 and 4.\n");
        }
    }

    return 0;
}
