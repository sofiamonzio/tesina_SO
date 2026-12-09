
/* CLIENT */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <netinet/in.h>
#include<signal.h>
#include "helper.h"

#define MAX_LINE (1000)

int conn_s;     /* connection socket */
int ParseCmdLine(int, char**, char**, char**);
int user_login(int);
int lettura_messaggi(int);
int spedizione_messaggio(int);
int eliminazione_messaggio(int);

void sigint_handler(int sig){

        write(STDOUT_FILENO,"Client: chiusura connessione\n",29);

        /* Close socket */

        if(close(conn_s)<0){
                printf("Client: errore close\n");
                _exit(EXIT_FAILURE);
        }
        _exit(0);

}

int main(int argc, char* argv[]){

        short int port;                 /* port number */
        struct sockaddr_in servaddr;    /* socket address struct */
        char buffer[MAX_LINE];          /* buffer for messages */
        char* endptr;                   /* for strtol */
        char* szPort;                   /* Holds remote IP port */
        char* szAddress;                /* Holds remote IP address */
        struct hostent *he;
        int n;

        he=NULL;

        /* Get args line */

        ParseCmdLine(argc, argv, &szAddress, &szPort);

        port=strtol(szPort, &endptr,0);

        if(*endptr){
                printf("Client: porta non trovata\n");
                exit(EXIT_FAILURE);
        }

        /* Create listening socket */

        if((conn_s=socket(AF_INET, SOCK_STREAM,0))<0){
                printf("Client: errore socket\n");
                exit(EXIT_FAILURE);
        }

        signal(SIGINT, sigint_handler);

        /* Set all bytes in socket addr struct to zero and fill in with relevant members with datas */

        memset(&servaddr, 0, sizeof(servaddr));
        servaddr.sin_family=AF_INET;
        servaddr.sin_port= htons(port);

        /*  Set the remote IP address  */

        if(inet_aton(szAddress, &servaddr.sin_addr)==0){
                printf("Client: indirizzo IP non valido\n Client: risoluzione nome...");
                if((he=gethostbyname(szAddress))==NULL){
                        printf("fallita\n");
                        exit(EXIT_FAILURE);
                }
                printf("riuscita\n");
                servaddr.sin_addr=*((struct in_addr*)he->h_addr);
        }

        /*  Connect to the remote echo server  */

        if(connect(conn_s, (struct sockaddr*)&servaddr, sizeof(servaddr))<0){
                printf("Client: errore connect\n");
                exit(EXIT_FAILURE);
        }
	
	for(int i=3; i>0; i--){
		printf("Client: inserire le proprie credenziali. Tentativi rimasti: %d\n",i);

		/* Login */

		int result = user_login(conn_s);

		if(result==1){

			printf("\nClient: utente identificato\n");

                	/* Client interaction */

	                while(1){

				printf("\nClient: Digitare uno dei seguenti numeri per accedere al servizio desiderato:\n 1 - Lettura di tutti i messaggi ricevuti\n 2 - Spedizione di un nuovo messaggio ad uno degli utenti nel sistema\n 3 - Cancellare dei messaggi ricevuti\n 4 - Uscire dal sistema\n\n");

	                        if(fgets(buffer,MAX_LINE,stdin)!=NULL){
        	                        buffer[strcspn(buffer,"\n")]='\0';
                	                if(strlen(buffer)==1){
                        	                n=atoi(buffer);
                                	        if(n>=1 && n<=4){
                                        	        buffer[strcspn(buffer,"\0")]='\n';
                                                	Writeline(conn_s,buffer,strlen(buffer));

                                                	/* Caso 1: Lettura di tutti i messaggi ricevuti */

							if(n==1){
								if(lettura_messaggi(conn_s)<0){
									printf("\nClient: server disconnesso\n");
									break;
								}
							}

							/* Caso 2: Spedizione di un nuovo messaggio ad uno degli utenti nel sistema */

							else if(n==2){
								result= spedizione_messaggio(conn_s);
								if(result==1) printf("\nClient: messaggio inviato correttamente\n");
								else if(result<0){
									printf("\nClient: server disconnesso\n");
                                        	                        break;
                                                	        }	
							}

							/* Caso 3: Cancellare dei messaggi ricevuti */

							else if(n==3){

								result= lettura_messaggi(conn_s);
								if(result<0){
                        	                                        printf("\nClient: server disconnesso\n");
                                	                                break;
                                        	                }
								else if(result==0) continue;

								result= eliminazione_messaggio(conn_s);
	                                                        if(result==1) printf("\nClient: messaggio eliminato correttamente\n");
        	                                                else if(result<0){
                	                                                printf("\nClient: server disconnesso\n");
                        	                                        break;
                                	                        }
								else printf("\nClient: messaggio non trovato o non eliminato correttamente\n");
							}

							/* Caso 4: Uscire dal sistema */

							else break;
						}
						else printf("\nAzione non riconosciuta\n");
					}
                                	else printf("\nAzione non riconosciuta\n");
                        	}
	                        else break;
        	        }
        	}

		else if (result==0){
			printf("\nClient: utente non identificato\n");
			continue;
		} 

		else printf("\nClient: server disconnesso\n");

	        /* Close socket */
 
	        if(close(conn_s)<0){
                		printf("Client: errore close\n");
	                exit(EXIT_FAILURE);
        	}
        	exit(0);
	}

	printf("\nClient: numero di tentativi esaurito. Disconnessione...\n");

	/* Close socket */
 
        if(close(conn_s)<0){
                printf("Client: errore close\n");
                exit(EXIT_FAILURE);
        }
	exit(0);
}


int ParseCmdLine(int argc, char *argv[], char **szAddress, char **szPort) {
    int n = 1;

    while ( n < argc )
        {
                if ( !strncmp(argv[n], "-a", 2) || !strncmp(argv[n], "-A", 2) ) {
                    *szAddress = argv[++n];
                }
                else
                        if ( !strncmp(argv[n], "-p", 2) || !strncmp(argv[n], "-P", 2) ) {
                            *szPort = argv[++n];
                        }
                        else
                                if ( !strncmp(argv[n], "-h", 2) || !strncmp(argv[n], "-H", 2) ) {
                                        printf("Sintassi:\n\n");
                                        printf("    client -a (indirizzo server) -p (porta del server) [-h].\n\n");
                                        exit(EXIT_SUCCESS);
                                }
                ++n;
    }
        if (argc==1) {
                printf("Sintassi:\n\n");
                printf("    client -a (indirizzo server) -p (porta del server) [-h].\n\n");
                exit(EXIT_SUCCESS);
        }
    return 0;
}

int user_login(int conn_s){

        char buffer[MAX_LINE];
        char user[32];
        char password[32];

        while(1){
        printf("\nInserire nome utente valido:\n");
                if(fgets(user,sizeof(user),stdin)!=NULL){
                        user[strcspn(user,"\n")]='\0';
                        if(strlen(user)==0 || strchr(user,' ')) continue;
                        break;
                }
        }
        while(1){
                printf("\nInserire password:\n");
                if(fgets(password,sizeof(password),stdin)!=NULL){
                        password[strcspn(password,"\n")]='\0';
                        if(strlen(password)==0|| strchr(password,' ')) continue;
                        break;
                }
        }

        snprintf(buffer,MAX_LINE,"%s %s\n",user,password);
        Writeline(conn_s,buffer,strlen(buffer));
        memset(buffer,0,sizeof(char)*strlen(buffer));

        if(Readline(conn_s,buffer,MAX_LINE)<=0) return -1;
        buffer[strcspn(buffer,"\n")]='\0';
        if(strcmp("SI",buffer)==0) return 1;
        return 0;
}

int lettura_messaggi(int conn_s){

        char buffer[MAX_LINE];

        if(Readline(conn_s,buffer,MAX_LINE)<=0) return -1;
        buffer[strcspn(buffer,"\n")]='\0';
        if(strcmp(buffer,"ENDFILE")==0){
                printf("\nClient: Non sono presenti messaggi\n");
                return 0;
        }
        printf("%s\n",buffer);
        while(1){
                if(Readline(conn_s,buffer,MAX_LINE)<=0) return -1;
                buffer[strcspn(buffer,"\n")]='\0';
                if(strcmp(buffer,"ENDFILE")==0) return 1;
                printf("%s\n",buffer);
        }
}

int spedizione_messaggio(int conn_s){

        char buffer[MAX_LINE];

        printf("\nClient: inserire user destinatario del messaggio:\n");
        if(fgets(buffer,sizeof(buffer),stdin)!=NULL) Writeline(conn_s,buffer,strlen(buffer));
        if(Readline(conn_s,buffer,MAX_LINE)<=0) return -1;
        buffer[strcspn(buffer,"\n")]='\0';

        if(strcmp(buffer,"SI")==0){
                printf("\nClient: inserire oggetto del messaggio\n");
                if(fgets(buffer,sizeof(buffer),stdin)!=NULL) Writeline(conn_s,buffer,strlen(buffer));
                printf("\nClient: inserire messaggio\n");
                if(fgets(buffer,sizeof(buffer),stdin)!=NULL) Writeline(conn_s,buffer,strlen(buffer));

                /* Clients see if the message is correctly sent */

                if(Readline(conn_s,buffer,MAX_LINE)<=0) return -1;
                buffer[strcspn(buffer,"\n")]='\0';
                if(strcmp(buffer,"INVIATO")==0) return 1;
                else printf("\nClient: errore di invio messaggio\n");
        }
        else printf("\nClient: utente destinatario non riconosciuto\n");
        return 0;
}

int eliminazione_messaggio(int conn_s){

	char buffer[MAX_LINE];

	printf("Client: Indicare il numero del messaggio che vuole essere eliminato\n");

        if(fgets(buffer,MAX_LINE,stdin)!=NULL) Writeline(conn_s,buffer,strlen(buffer));

        if(Readline(conn_s,buffer,MAX_LINE)<=0) return -1;
	buffer[strcspn(buffer,"\n")]='\0';
	if(strcmp(buffer,"NO")==0) return 0;
        else return 1;

}
