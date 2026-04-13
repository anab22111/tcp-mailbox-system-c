#include<stdio.h>
#include<string.h>    //strlen
#include <stdlib.h>      //exit codes
#include<sys/socket.h>
#include<arpa/inet.h> //inet_addr
#include<unistd.h>    //write
#include <pthread.h>
#include <time.h>

#define IP_ADDRESS "127.0.0.1"
#define PORT 12345
#define DEFAULT_BUFLEN 1000

#define MAX_MSG_LEN 500
#define MAX_MSG_NMB 100
#define MAX_EMAIL_LEN  50
#define MAX_EMAIL_USERS  200

const char* commandMenu = 
    "\n           ----------------------------------------------------------\n"
    "                           Enter your next command:\n"
    "           Logout  Send  Check  Stat  Receive  Delete  Clear\n"
    "           ----------------------------------------------------------\n";

//Structure of one message
typedef struct {
    int id;                   //number of message in inbox
    char text[MAX_MSG_LEN];   
    char to[MAX_EMAIL_LEN];
    char from[MAX_EMAIL_LEN];    
    char type[20];           //type of message
    long timestamp;
} Message;

//Structure of the shared emailbox
typedef struct {
    char email[MAX_EMAIL_LEN];      //email of the user
    Message inbox[MAX_MSG_NMB];     //inbox of the user
    int counter;                    //how many messages in total in inbox
    int saleCnt;                    //counters for keeping track of how many messages there are for each type
    int workCnt;
    int eduCnt;
    int otherCnt;
    pthread_mutex_t userMutex;      //mutex used when accessing the users email box
} EmailBox;

//make mutex for the shared email box
//used when users want to login
static pthread_mutex_t sharedMutex;

int userCnt = 0;                    //total number of email users
EmailBox users[200];  

static int cs[MAX_EMAIL_USERS];    //an array of clients(users) sockets

//function to get the current time when sending a message
long GetMillis() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (ts.tv_sec * 1000L) + (ts.tv_nsec / 1000000L);   //conversion of seconds to milliseconds
}

//function for receiving messages from clients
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

//function for sending messages to client 
void SendMessage(int cSocket, const char*msg){

    if(send(cSocket , msg , strlen(msg), 0) < 0){
        printf("Message sending failed");
    }else{
        printf("Message \"%s\" successfully sent to client\n\n", msg);
    }
}

//main function of thread
void *processing(void* cs){
    char clientMessage[DEFAULT_BUFLEN];
    int readSize; 
    int clientSocket = *(int *)cs;

    int userID = 0;    //id of the client whose thread it is, used for identifying the user when sending a message 


    while(1){
    
        //server waiting for the command from the client
        if(ReadMessage(clientSocket, clientMessage, DEFAULT_BUFLEN) <= 0){
            close(clientSocket);
            return NULL;
        }

        char serverMessage[DEFAULT_BUFLEN];         //used for storing server messages

        //if the client doesn't type in Login, he can't continue
        if(strcmp(clientMessage, "Login") != 0){ 
            sprintf(serverMessage, "           If you want to continue, you have to type in Login\n           Try again!");
            SendMessage(clientSocket, serverMessage);
            continue;
        }

        sprintf(serverMessage, "\n\n                         Enter your email:\n               ");
        SendMessage(clientSocket, serverMessage);

        //receives a message with the email
        if(ReadMessage(clientSocket, clientMessage, DEFAULT_BUFLEN) <= 0){
            close(clientSocket);
            return NULL;
        }

        //lock the mutex when checking to see if the email exists
        //and when adding new user to the shared EmailBox
        pthread_mutex_lock(&sharedMutex);      //start of critical section
        
        int alreadyUser = -1;  
        for(int i = 0; i < userCnt; i++){                    //check to see if the email exists in the EmailBox
            if(strcmp(users[i].email, clientMessage) == 0){ 
                alreadyUser = i;
                userID = alreadyUser;
                break;
            }
        }


        if(alreadyUser == -1){                                      //if the email doesn't exist, add it to the shared EmailBox
            strcpy(users[userCnt].email, clientMessage);
            users[userCnt].counter = 0;                             //zero messages at the beginning
            pthread_mutex_init(&users[userCnt].userMutex, NULL);    //inicialize the users mutex
            userID = userCnt;                                       //assign the id to the new user
            userCnt++;                                              //increment the counter for total users in the shared EmailBox
        }

        //unlock the mutex when finished with using the shared emailbox
        pthread_mutex_unlock(&sharedMutex);     //end of critical section

        const char* prompt1 = commandMenu;         //at the beggining it shows the main menu
        
        while(1){
            SendMessage(clientSocket, prompt1);

            //receives a message with the next command
            if(ReadMessage(clientSocket, clientMessage, DEFAULT_BUFLEN) <= 0){
                close(clientSocket);
                return NULL;
            }

            //check which command the client sent
            if(strcmp(clientMessage, "Logout") == 0){         //user wants to logout

                sprintf(serverMessage, "                           Logout successful!");
                SendMessage(clientSocket, serverMessage);            //if the user wants to Logout, go to the beginning where
                break;                                        //the server asks for the next user to login

            }else if (strcmp(clientMessage, "Send") == 0) {   //user wants to send a message

  
                int receiverId = -1;
                char prompt[DEFAULT_BUFLEN] = "\n                      Send to (email) or Cancel: ";

                while (1) {
                    SendMessage(clientSocket, prompt);

                    //receives the email to who the user wants to send the message
                    if(ReadMessage(clientSocket, clientMessage, DEFAULT_BUFLEN) <= 0){
                        close(clientSocket);
                        return NULL;
                    }

                    //if the user cancels sending, bring him back to the beginning where the server asks for the next command
                    if (strcmp(clientMessage, "Cancel") == 0) {
                        receiverId = -1;
                        prompt1 = commandMenu;
                        break;
                    }                    

                    //check if the destination email exists in the shared EmailBox
                    for (int i = 0; i < userCnt; i++) {
                        if (strcmp(users[i].email, clientMessage) == 0) {    
                            receiverId = i;              //if the email exists, remember the id of the user (to who the message is being sent to)
                            break;
                        }
                    }

                    if (receiverId != -1) {
                        break;                                         //if the email exists, exit the while and continue with sending the message
                    } else {
                        strcpy(prompt, "        Email is non-existant! Try again or Cancel.\n");  //if the email doesn't exist change the prompt that's
                    }                                                                     // going to be sent in the next iteration of while
                }
                
                if (receiverId != -1) {
                    //ask the user what type of message he wants to send
                    sprintf(serverMessage, "                Type (SALE, EDUCATION, WORK, OTHER): ");
                    SendMessage(clientSocket, serverMessage);
                    
                    //receives an answer with the type of message
                    if(ReadMessage(clientSocket, clientMessage, DEFAULT_BUFLEN) <= 0){
                        close(clientSocket);
                        return NULL;
                    }

                    //lock the mutex of the user who is recieving the message
                    pthread_mutex_lock(&users[receiverId].userMutex);
        
                    //check which type was sent and increase the type's counter in the destination email
                    if(strcmp(clientMessage, "SALE") == 0) users[receiverId].saleCnt++;
                    else if(strcmp(clientMessage, "EDUCATION") == 0) users[receiverId].eduCnt++;
                    else if(strcmp(clientMessage, "WORK") == 0) users[receiverId].workCnt++;
                    else users[receiverId].otherCnt++;

                    //get the total number of messages in the destination email
                    int cnt = users[receiverId].counter;                     //used for id-ing the message in the destination emails inbox

                    //memorise the time when the message is sent 
                    users[receiverId].inbox[cnt].timestamp = GetMillis();

                    //memorise the type of message and from who it is
                    strcpy(users[receiverId].inbox[cnt].type, clientMessage);
                    strcpy(users[receiverId].inbox[cnt].from, users[userID].email);
                    users[receiverId].inbox[cnt].id = cnt;

                    //ask the user to type in the body of the message
                    sprintf(serverMessage, "                BODY: ");
                    SendMessage(clientSocket, serverMessage);

                    //receives the body of the message
                    if(ReadMessage(clientSocket, clientMessage, DEFAULT_BUFLEN) <= 0){
                        close(clientSocket);
                        return NULL;
                    }

                    //memorise the body of the message
                    strcpy(users[receiverId].inbox[cnt].text, clientMessage);

                    //increase the number of total messages in the destination emails inbox
                    users[receiverId].counter++;

                    //after memorising the message unlock the users mutex
                    pthread_mutex_unlock(&users[receiverId].userMutex);

                    //tell user that the message was sent sucessfully
                    sprintf(serverMessage, "\n                       Message successfully sent!\n\n");
                    strcat(serverMessage, commandMenu);
                    prompt1 = serverMessage;

                    //go to the beginning of the while to ask the user for his next command
                }
            }else if(strcmp(clientMessage, "Check")==0){     //user wants to check how many messages he has in his inbox
                
                
                pthread_mutex_lock(&users[userID].userMutex);       //to assure the correct value of the counter is being read lock the mutex
                int cnt = users[userID].counter;
                pthread_mutex_unlock(&users[userID].userMutex);     //when finished reading unlcok the mutex

                if(cnt == 1){
                    sprintf(serverMessage, "           There is currently %d new message in your inbox.\n\n", cnt);
                    strcat(serverMessage, commandMenu);
                    prompt1 = serverMessage;
                }else if(cnt > 0){
                    sprintf(serverMessage, "           There are currently %d new messages in your inbox.\n\n", cnt);
                    strcat(serverMessage, commandMenu);
                    prompt1 = serverMessage;
                }else{
                    sprintf(serverMessage, "           There are currently zero messages in your inbox.\n\n");
                    strcat(serverMessage, commandMenu);
                    prompt1 = serverMessage;
                }
                
          

            }else if(strcmp(clientMessage, "Stat") == 0){    //user wants to check the statistic of all of his messages
               
                pthread_mutex_lock(&users[userID].userMutex);      //before reading the values lock mutex to assure correct reading

                //send the number of all the counters for the type od messages
                sprintf(serverMessage, "\n             You currently have the following number of messages:\n              SALE: %d\n              WORK: %d\n              EDUCATION: %d\n              OTHER: %d\n              ---------\n              TOTAL: %d\n", users[userID].saleCnt, users[userID].workCnt, users[userID].eduCnt, users[userID].otherCnt, users[userID].counter);
    
                pthread_mutex_unlock(&users[userID].userMutex);     //when finished reading unlock mutex

                strcat(serverMessage, commandMenu);
                prompt1 = serverMessage;
    
            }else if(strcmp(clientMessage, "Clear") == 0){   //user wants to delete all of his messages

                //get total number of messages in the users inbox
                int cnt = users[userID].counter;

                //lock mutex when deleting the messeges
                pthread_mutex_lock(&users[userID].userMutex);

                //delete the messages
                for(int i = 0; i < cnt; i++){
                    strcpy(users[userID].inbox[i].text, "");
                }

                //reset all the counters to zero
                users[userID].counter = 0;
                users[userID].saleCnt = 0;
                users[userID].workCnt = 0;
                users[userID].eduCnt = 0;
                users[userID].otherCnt = 0;

                //when finished unlcok mutex
                pthread_mutex_unlock(&users[userID].userMutex);

                //tell user the process was done successfully
                sprintf(serverMessage, "\n         All messages successfully deleted! \n\n");
                strcat(serverMessage, commandMenu);
                prompt1 = serverMessage;

            }else if(strcmp(clientMessage, "Receive") == 0){    //user wants to open one of his messages

                if(users[userID].counter != 0){                //check if there are any messages in the users inbox
                    
                    char msg[DEFAULT_BUFLEN];
                    strcpy(serverMessage, "");

                    sprintf(msg, "              Choose the message you want to open:\n");
                    strcat(serverMessage, msg);
    
                    //lock mutex before listing the messages and opening them
                    pthread_mutex_lock(&users[userID].userMutex);

                    //go through all of the users messages and print from who they are from and when they were received(sent)
                    //print from newest to oldest
                    for(int i = users[userID].counter-1; i >= 0; i--){
                        long ms = users[userID].inbox[i].timestamp; 
                        //conversion of time to minutes and seconds 
                        int totalSeconds = ms / 1000;
                        int minutes = totalSeconds / 60;
                        int seconds = totalSeconds % 60;

                        sprintf(msg, "%d. From: %s --> ", users[userID].counter - i, users[userID].inbox[i].from);
                        strcat(serverMessage, msg);

                        sprintf(msg, "Sent at: %dm:%ds\n", minutes, seconds);
                        strcat(serverMessage, msg);
                    }

                    //send the list of messages
                    SendMessage(clientSocket, serverMessage);

                    //receive the number of the message to open
                    if(ReadMessage(clientSocket, clientMessage, DEFAULT_BUFLEN) <= 0){
                        close(clientSocket);
                        return NULL;
                    }

                    //conversion of char to int
                    //used for id-ing the message
                    int messageId = atoi(clientMessage);
                    //get wanted message
                    int index = users[userID].counter - messageId; 

                    //get all the prompts from the wanted message and send them
                    
                    sprintf(msg, "From: %s\n", users[userID].inbox[index].from);
                    strcpy(serverMessage,msg);

                    sprintf(msg, "Type: %s\n" ,users[userID].inbox[index].type);
                    strcat(serverMessage,msg);

                    sprintf(msg, "Body: %s\n", users[userID].inbox[index].text);
                    strcat(serverMessage,msg);

                    strcat(serverMessage,commandMenu);

                    prompt1 = serverMessage;
                    pthread_mutex_unlock(&users[userID].userMutex);

                }else{            //if there are no messages to open, inform the user about it

                    strcpy(serverMessage, "                    You have zero messages in your inbox.\n\n");
                    SendMessage(clientSocket, serverMessage);
                    prompt1 = commandMenu;
                }

                
                
            }else if(strcmp(clientMessage, "Delete") == 0){     //user wants to delete a certain message
                char msg[DEFAULT_BUFLEN];
                strcpy(serverMessage, "");

                if(users[userID].counter != 0){    //check if there are any messages in inbox to delete
                   
                    sprintf(msg, "              Choose the message you want to delete\n");
                    strcat(serverMessage, msg);

                    //go through all of the users messages and print from who they are and when they were received(sent)
                    //print from newest to oldest
                    for(int i = users[userID].counter-1; i >= 0; i--){
                        long ms = users[userID].inbox[i].timestamp;
                        //conversion of time to minutes and seconds 
                        int totalSeconds = ms / 1000;
                        int minutes = totalSeconds / 60;
                        int seconds = totalSeconds % 60;

                        sprintf(msg, "%d. From: %s --> ", users[userID].counter - i, users[userID].inbox[i].from);
                        strcat(serverMessage, msg);


                        sprintf(msg, "Sent at: %d m : %d s\n", minutes, seconds);
                        strcat(serverMessage, msg);
                    }

                    //send the list
                   SendMessage(clientSocket, serverMessage);

                    //receive the number of the message to delete
                    if(ReadMessage(clientSocket, clientMessage, DEFAULT_BUFLEN) <= 0){
                        close(clientSocket);
                        return NULL;
                    }
                    //conversion form char to int
                    //used for id-ing the message
                    int seqNumber = atoi(clientMessage);
                    int index = users[userID].counter - seqNumber; 

                    //lock the users mutex when deleting the message
                    pthread_mutex_lock(&users[userID].userMutex);

                    //decrement the counter for the type of message that was deleted
                    if(strcmp(users[userID].inbox[index].type, "SALE") == 0){
                        users[userID].saleCnt--;
                    }
                    else if(strcmp(users[userID].inbox[index].type, "WORK") == 0){
                        users[userID].workCnt--;
                    }
                    else if(strcmp(users[userID].inbox[index].type, "EDUCATION") == 0){
                        users[userID].eduCnt--;
                    }
                    else{
                        users[userID].otherCnt--;
                    }

                    //go through inbox and move the messages to be in correct order
                    for(int i = index; i <  users[userID].counter; i++){     //starting from the deleted message, move the next message one place before

                        strcpy(users[userID].inbox[i].to, users[userID].inbox[i+1].to);
                        strcpy(users[userID].inbox[i].from, users[userID].inbox[i+1].from);
                        strcpy(users[userID].inbox[i].text, users[userID].inbox[i+1].text);
                        strcpy(users[userID].inbox[i].type, users[userID].inbox[i+1].type);
                        users[userID].inbox[i].timestamp = users[userID].inbox[i+1].timestamp;
                    }

                    //decrement the number of total messages in inbox
                    users[userID].counter --;

                    //when finished with deleting the message unlock the mutex
                    pthread_mutex_unlock(&users[userID].userMutex);

                    strcpy(serverMessage, "                Message successfully deleted!\n\n");
                    strcat(serverMessage, commandMenu);
                    prompt1 = serverMessage; 


                }else{
                    //if there are no messages to delete, inform the user about it
                    strcpy(serverMessage, "                There are zero messages in your inbox.\n");
                    SendMessage(clientSocket, serverMessage);
                    prompt1 = commandMenu;
                }
                 
            }
            else{   //the user typed in a non existant command
                prompt1 = "               You have chosen a non-existan command. Please try again!\n";
            }
        }

    }

    //close server socket
    close(clientSocket);
    return NULL;
}

int main(int argc , char *argv[])
{
    int serverSocketFd;

    socklen_t len;

    struct sockaddr_in serverAddress;
    struct sockaddr_in clientAddress;

    srand(time(NULL));

    //inicialization of the global mutex used for the shared email box
    pthread_mutex_init(&sharedMutex, NULL);
   
    //Create socket
    serverSocketFd = socket(AF_INET , SOCK_STREAM , 0);
    if (serverSocketFd == -1)
    {
        perror("Socket creation failed");
        return EXIT_FAILURE;
    }
    else
    {
        printf("Socket successfully created\n\n");
    }

    //Prepare the sockaddr_in structure
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(PORT);

    //Bind
    if(bind(serverSocketFd,(struct sockaddr *)&serverAddress , sizeof(serverAddress)) < 0)
    {
        //print the error message
        perror("Bind failed. Error");
        return EXIT_FAILURE;
    }
    else
    {
        printf("Socket bound sccessfully to [%s:%hu]\n\n", inet_ntoa(serverAddress.sin_addr), ntohs(serverAddress.sin_port));
    }

    //Listen
    listen(serverSocketFd , 3);

    //Accept and incoming connection
    printf("Waiting for incoming connections...\n\n");
    len = sizeof(struct sockaddr_in);

    for(int i = 0; i < 200; i++){
        cs[i] = accept(serverSocketFd, (struct sockaddr *)&clientAddress, (socklen_t*)&len);

        if(cs[i] < 0)
        {
            perror("Accept client failed");
            return EXIT_FAILURE;
        }
        else
        {
            printf("Client [%s:%hu] connection successfully accepted\n\n", inet_ntoa(clientAddress.sin_addr), ntohs(clientAddress.sin_port));
        }

        pthread_t t;
        pthread_create(&t, NULL, processing, &cs[i]);

    }

    return 0;
}


