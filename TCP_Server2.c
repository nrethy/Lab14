/**********************************************
*  Filename: TCP_Server2.c
*  Description: TCP server for banking app
*  Author: Noah Rethwisch
*  Date: 12/7/2026
*  Note: gcc -o Server TCP_Server2.c
***********************************************/  
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/ip.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <time.h>

// define some constants 
#define MAX 256
#define SERVER_HOST "localhost"
#define SERVER_IP "172.18.87.93" //"127.0.0.1" $hostname -I
#define BUFLEN 256
#define SERVER_PORT 1234

char line[BUFLEN];
struct sockaddr_in server_addr, client_addr;
int mysock, csock, r, len, n;

int server_init();

struct account{
    int pin;
    double balance;
};

int main (void)
{
  FILE *fp = fopen("output.txt", "w");
  if(fp == NULL){
    perror("fopen");
    return 1;
  }
  int acc_count = 1;
  struct account *accounts = malloc(acc_count * sizeof(struct account));
  accounts[0].pin = 123;
  accounts[0].balance = 1000.00;
  int state = 0;
  const char acc_query[] = "Enter account number: ";
  const char command[] = "Enter command (withdraw <amount>, deposit <amount>, balance, exit): ";
  const char bal[] = "Current Balance: ";
  char line[MAX];
  server_init();
  while (1){
        printf("server: accepting new connection ...\n");
        len = sizeof(client_addr);
        csock = accept(mysock, (struct sockaddr *)&client_addr, &len);
        if (csock < 0)
        {
        printf("server accept error \n");
        }
        printf("server accepted a client connection from \n");
        //printf("Client: IP= %s port=%d", inet_ntoa(client_addr.sin_addr.s_addr), ntohs(client_addr.sin_port));
        printf("Client: IP= %s port=%d \n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
    
    while(1){
        int acc;
        strcpy(line, acc_query);
        send(csock, line, MAX, 0);
        while(state == 0){
            n = recvfrom(csock, line, MAX, 0, NULL, NULL);
            if(n<=0){
                break;
            }
            line[n] = '\0';

            for(int i=0; i<acc_count; i++){
                if(accounts[i].pin == atoi(line)){
                    state = 1;
                    acc = i;
                    break;
                }
            }
            if(state == 1){
                strcpy(line, command);
            }else{
                strcpy(line, acc_query);
            }
            send(csock, line, MAX, 0);
        }
        while(1){
            n = recvfrom(csock, line, MAX, 0, NULL, NULL);
            char first[12];
            char message[MAX];
            time_t now = time(NULL);
            char log[MAX];
            double amount = 0;
            sscanf(line,"%11s %lf",first,&amount);
            if(strcmp(first, "withdraw") == 0){
                if(accounts[acc].balance - amount < 0){
                    strcpy(message, "Overdraft, this withdrawal exceedes your balance\nEnter command (withdraw <amount>, deposit <amount>, balance, exit): ");
                   snprintf(log, MAX, "%s\n - Account %d - Withdrawal of $%.2lf unsuccessful. New Balance: $%.2lf\n\n",ctime(&now),accounts[acc].pin, amount,accounts[acc].balance);
                }else{
                    accounts[acc].balance-=amount;
                    snprintf(message, MAX, "Your new balance is %.2f, Your withdrawal of %.2f was successful\n%s", accounts[acc].balance, amount, command); 
                    snprintf(log, MAX, "%s\n - Account %d - Withdrawal of $%.2lf successful. New Balance: $%.2lf\n\n",ctime(&now),accounts[acc].pin, amount,accounts[acc].balance);
                }
            }else if(strcmp(first, "deposit") == 0){
                accounts[acc].balance+=amount;
                snprintf(message, MAX, "Your new balance is %.2f, deposit of %.2f was successful\n%s", accounts[acc].balance, amount, command);
                snprintf(log, MAX, "%s\n - Account %d - Deposit of $%.2lf successful. New Balance: $%.2lf\n\n",ctime(&now),accounts[acc].pin, amount,accounts[acc].balance);
            }else if(strcmp(first, "balance") == 0){
                strcpy(log, "");
                snprintf(message, MAX, "Your balance is %.2f\n%s", accounts[acc].balance, command);
            }else if(strcmp(first, "exit") == 0){
                strcpy(log, "");
                return 0;
            }else{
                snprintf(message, MAX, "Invalid Response\n%s", command);
                strcpy(log, "");
            }
            send(csock,message,MAX,0);
            fprintf(fp, "%s", log);
            fflush(fp);
        }
    }
    fclose(fp);
    return 0;
  }
}
int server_init(){
    printf("create stream socket\n");
    mysock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (mysock < 0)
    {
        printf("socket call failed\n");
    }
    printf("fill server address with host IP and Port number\n");
    server_addr.sin_family = AF_INET;
    //inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(SERVER_PORT);
    printf("bind the socket");
    r = bind(mysock, (struct sockaddr*)&server_addr, sizeof(server_addr));
    if (r<0)
    {
        printf("bind failed\n");
    }
    printf("server is listening  ...\n");
    listen(mysock, 5); // queue length of 5
    printf("server init done\n");
}
