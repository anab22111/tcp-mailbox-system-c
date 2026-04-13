#include <stdio.h>      //printf
#include <stdlib.h>      //exit codes
#include <string.h>     //strlen
#include <sys/socket.h> //socket
#include <arpa/inet.h>  //inet_addr
#include <fcntl.h>     //for open
#include <unistd.h>    //for close


#define IP_ADDRESS "127.0.0.1"
#define PORT 12345
#define DEFAULT_BUFLEN 512

const char* welcomeMenu = 
    "\n           **********************************************************\n"
    "                             WELCOME TO EMAIL\n"
    "           ----------------------------------------------------------\n"
    "                          to start type in Login!\n"
    "           ***********************************************************\n";


//get input from user
void GetInput(char *msg){
    printf(">>");
    fgets(msg, DEFAULT_BUFLEN, stdin);
    msg[strcspn(msg, "\r\n")] = 0; 
}

//function for receiving messages from server 
int ReadMessage(int cSocket,char* msg, int msgLen){
    int readSize = recv(cSocket, msg, msgLen-1, 0);

    if(readSize == 0){
        return 0;  
    }else if(readSize == -1){
        perror("Recvive clien message failed failed");
        return -1;  
    }

    msg[readSize] = '\0';
    printf("%s\n", msg);
    
    return readSize;
}

//function for sending messages to server 
void SendMessage(int cs, const char*msg){

    if(send(cs , msg , strlen(msg), 0) < 0)
    {
        printf("Message sending failed");
    }
}

int main(int argc , char *argv[])
{
    int clientSocket;
    struct sockaddr_in serverAddress;

    char serverMessage[DEFAULT_BUFLEN];

    //Create socket
    clientSocket = socket(AF_INET , SOCK_STREAM , 0);
    if (clientSocket == -1)
    {
        perror("Socket creation failed");
        return EXIT_FAILURE;
    }
    else
    {
        printf("Socket successfully created\n\n");
    }

    //Set server IP address and port
    serverAddress.sin_addr.s_addr = inet_addr(IP_ADDRESS);
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);

    //Connect to server
    if (connect(clientSocket , (struct sockaddr *)&serverAddress , sizeof(serverAddress)) < 0)
    {
        perror("Failed to connect");
        return EXIT_FAILURE;
    }
    else
    {
        printf("Successfully connected to server [%s:%hu]\n\n", inet_ntoa(serverAddress.sin_addr), ntohs(serverAddress.sin_port));
    }

    while(1){

        printf("%s", welcomeMenu);

        char clientMessage[DEFAULT_BUFLEN];

        //user writes a command he wants
        GetInput(clientMessage);
        clientMessage[strcspn(clientMessage, "\r\n")] = 0; 

        //send command to server
        SendMessage(clientSocket, clientMessage);

        //receive a message to Login
        if(ReadMessage(clientSocket, serverMessage, DEFAULT_BUFLEN) <= 0){
            close(clientSocket);
            return 0;
        }
        
        //if user didn't write Login, go back to start to erite Login
        if(strcmp(serverMessage, "           If you want to continue, you have to type in Login\n           Try again!") == 0){
            continue;
        }
    
        //enter email
        GetInput(clientMessage);

        //send email to server
        SendMessage(clientSocket, clientMessage);

        while(1){

            //receive a message to enter new command
            if(ReadMessage(clientSocket, serverMessage, DEFAULT_BUFLEN) <= 0){
                close(clientSocket);
                return 0;
            }

            //enter new command
            GetInput(clientMessage); 
        
            //send new command to server
            SendMessage(clientSocket, clientMessage);

            //compare what command the user entered
            if(strcmp(clientMessage, "Logout") == 0){          //user wants to logout
                
                //recevie successful logout message
                if(ReadMessage(clientSocket, serverMessage, DEFAULT_BUFLEN) <= 0){
                    close(clientSocket);
                    return 0;
                }
                break;  //go back to the start menu

            }else if (strcmp(clientMessage, "Send") == 0) {     //user want to send a message

                while (1) {
                    //receive send to or cancel
                    if(ReadMessage(clientSocket, serverMessage, DEFAULT_BUFLEN) <= 0){
                        close(clientSocket);
                        return 0;
                    }

                    //enter email or cancel
                    GetInput(clientMessage);
                    SendMessage(clientSocket, clientMessage);

                    if (strcmp(clientMessage, "Cancel") == 0) break;        //if user cancels go back to the command menu

                    //user wants to continue 
                    //receive either "Type..." or "Email is non-existant.."
                    if(ReadMessage(clientSocket, serverMessage, DEFAULT_BUFLEN) <= 0){
                        close(clientSocket);
                        return 0;
                    }

                    //check if server sent "Email is non-existant.."
                    if (strcmp(serverMessage, "        Email is non-existant! Try again or Cancel.\n") == 0) {   

                        GetInput(clientMessage);                         //enter new email or cancel
                        SendMessage(clientSocket, clientMessage);
                        continue; 
                    }
                       
                    //user wrote an existant email and server asked for the type of message
                    GetInput(clientMessage);                            //enter type of message
                    SendMessage(clientSocket, clientMessage);       //send type of message

                    //receive "BODY:"
                    if(ReadMessage(clientSocket, serverMessage, DEFAULT_BUFLEN) <= 0){
                        close(clientSocket);
                        return 0;
                    }
                    
                    GetInput(clientMessage);                          //enter body of the message
                    SendMessage(clientSocket, clientMessage);    //send body of the message

                    break; 
                }


            }else if(strcmp(clientMessage, "Check")==0 || strcmp(clientMessage, "Stat")==0 || strcmp(clientMessage, "Clear")==0){
                
            
 
            }else if(strcmp(clientMessage, "Receive") == 0){        //user wants to open a message

                //receive the list of messages
                if(ReadMessage(clientSocket, serverMessage, DEFAULT_BUFLEN) <= 0){
                    close(clientSocket);
                    return 0;
                }

                //check if there are any messages in inbox
                if(strcmp(serverMessage, "                    You have zero messages in your inbox.\n\n") != 0){
                    GetInput(clientMessage);                        //enter which message to open
                    SendMessage(clientSocket, clientMessage);   
                }

                //if there aren't any messages to open go back to command menu
                
            }else if(strcmp(clientMessage, "Delete") == 0){        //user want to delete a message
                
                //receive the list of messages
                if(ReadMessage(clientSocket, serverMessage, DEFAULT_BUFLEN) <= 0){
                    close(clientSocket);
                    return 0;
                }

                //check if there are any messages in inbox
                if(strcmp(serverMessage, "                There are zero messages in your inbox.\n") != 0){
                    GetInput(clientMessage);                            //enter which message to delete
                    SendMessage(clientSocket, clientMessage);
                }

                //if there aren't any messages to delete go back to command menu

            }
        }
    }

    //Close socket
    close(clientSocket);
    printf("Socket closed\n\n");

    return 0;
}

