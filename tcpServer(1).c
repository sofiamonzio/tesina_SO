
/* SERVER */

#include "helper.h"

#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <sys/wait.h>
#include <signal.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <semaphore.h>

#define MAX_LINE (1000)

int list_s;
int name_num=0;
char** sem_names;

int ParseCmdLine(int argc, char* argv[], char** szPort);
int user_login(int, char*);
int lettura_messaggi(int, char*,char*);
int spedizione_messaggio(int,char*);
int cancellazione_messaggio(int,char*,char*);
sem_t* open_sem(char*);
void inizialize_sem(void);


void sigint_handler(int sig){

        write(STDOUT_FILENO,"Server: chiusura\n",17);

	for(int i=0; i< name_num; i++) sem_unlink(sem_names[i]);

        if(close(list_s)<0){
                fprintf(stderr,"Server: errore close\n");
                _exit(EXIT_FAILURE);
        }
        _exit(0);

}

int main(int argc, char* argv[]){

        socklen_t sin_size;
        int conn_s;                     /* connection socket */
        short int port;                 /* port number */
        char* endptr;                   /* for strtol */
        struct sockaddr_in servaddr;
        struct sockaddr_in their_addr;

        /* Get args line */

        ParseCmdLine(argc, argv, &endptr);
        port= strtol(endptr,&endptr,0);
        if(*endptr){
                fprintf(stderr,"Server: porta non riconosciuta\n");
                exit(EXIT_FAILURE);
        }

        printf("Server in ascolto sulla porta %d\n",port);

        /* Listening socket */

        if((list_s=socket(AF_INET,SOCK_STREAM,0))<0){
                fprintf(stderr,"Server: errore creazione socket\n");
                exit(EXIT_FAILURE);
        }

        /* Set all bytes from struct sockaddr_in to 0 and set the right values */

        memset(&servaddr,0,sizeof(servaddr));
        servaddr.sin_family= AF_INET;
        servaddr.sin_port=htons(port);
        servaddr.sin_addr.s_addr=htonl(INADDR_ANY);

        /* Bind servaddr with the listening socket and listen */

        if(bind(list_s,(struct sockaddr*)&servaddr,sizeof(servaddr))<0){
                fprintf(stderr,"Server: errore bind\n");
                exit(EXIT_FAILURE);
        }

        if(listen(list_s,LISTENQ)<0){
                fprintf(stderr,"Server: errore listen\n");
                exit(EXIT_FAILURE);
        }
	
	/* Carica i semafori necessari, 1 per file user */

	inizialize_sem();

        signal(SIGINT,sigint_handler);
        signal(SIGCHLD, SIG_IGN);

        while(1){
                sin_size=sizeof(struct sockaddr_in);
                if((conn_s=accept(list_s,(struct sockaddr*)&their_addr,&sin_size))<0){
                        fprintf(stderr,"Server: errore accept\n");
                        exit(EXIT_FAILURE);
                }
                printf("Server: connessione da %s\n",inet_ntoa(their_addr.sin_addr));

                if(!fork()){

                        if(close(list_s)<0){
                                fprintf(stderr,"Server: errore close\n");
                                exit(EXIT_FAILURE);
                        }

			char buffer[MAX_LINE];
			int result;
			char* endptr;
			char uf[64];
			char user[32];

			for(int i=3;i>0;i--){

                	        /* Login */

				result= user_login(conn_s,user);

				/* Result of login */

				if(result<0){
					printf("Server: client disconnesso\n");
					break;
				}
				else if(result==1){

					printf("Server: utente trovato\n");
                        	        strcpy(buffer,"SI\n");
                                	Writeline(conn_s,buffer,strlen(buffer));

	                                snprintf(uf,sizeof(uf), "messaggi_%s.txt",user);

        	                        while(1){

                	                        result=0;

             	                           	if(Readline(conn_s,buffer,MAX_LINE)<=0){
                                                	printf("Server: client disconnesso\n");
                                                	break;
                                        	}
                                        	long l=strtol(buffer,&endptr,10);

                                        	/* Case 1: Lettura di tutti i messaggi ricevuti */

						if(l==1) lettura_messaggi(conn_s, uf, user);

						/* Case 2: Spedizione di un nuovo messaggio ad uno degli utenti nel sistema */

						else if(l==2){
							result= spedizione_messaggio(conn_s, user);

							if(result<0){
								printf("Server: client disconnesso\n");
								break;
							}
							else if(result==1){
								strcpy(buffer,"INVIATO\n");
								Writeline(conn_s,buffer,strlen(buffer));
							}
							else if(result==0){
								strcpy(buffer,"NO\n");
								Writeline(conn_s,buffer,strlen(buffer));
							}
						}
		
						/* Case 3: Cancellare dei messaggi ricevuti */

						else if(l==3){
							result= cancellazione_messaggio(conn_s,user,uf);
							
							if(result<0){
                        	                                printf("Server: client disconnesso\n");
                                	                        break;
                                        	        }
							else if(result==1){
								strcpy(buffer,"SI\n");
                        					Writeline(conn_s,buffer,strlen(buffer));
							}
							else if(result==0){
								strcpy(buffer,"NO\n");
        							Writeline(conn_s,buffer,strlen(buffer));
							}
						}	
					}
					break;
				}

				else{
        	                        printf("Server: utente non trovato\n");
                	                strcpy(buffer,"NO\n");
                        	        Writeline(conn_s,buffer,strlen(buffer));
                        	}
			}
        	        if(close(conn_s)<0){
                		fprintf(stderr,"Server: errore close\n");
                        	exit(EXIT_FAILURE);
                        }
                        exit(0);
                }
		
                if(close(conn_s)<0){
                        fprintf(stderr,"Server: errore close\n");
                        exit(EXIT_FAILURE);
                }
	}
}


int ParseCmdLine(int argc, char* argv[], char** szPort){

        int n=1;

        while(n<argc){
                if( !strncmp(argv[n],"-p",2) || !strncmp(argv[n],"-P",2) )
                        *szPort=argv[++n];
                else if( !strncmp(argv[n],"-h",2) || !strncmp(argv[n],"-H",2) ){
                        printf("Sintassi:\n\n");
                        printf("Server -p (porta)[-h]\n\n");
                        exit(EXIT_SUCCESS);
                }
                n++;
        }

        if(argc==1){
                printf("Sintassi:\n\n");
                printf("Server -p (porta)[-h]\n\n");
                exit(EXIT_SUCCESS);
        }

        return 0;
}


int user_login(int conn_s, char* user){

	char buffer[MAX_LINE];
	char b[MAX_LINE];  
        FILE* f;
	int ret=0;
                        
        if(Readline(conn_s,buffer,MAX_LINE)<=0)	return -1;

        if((f=fopen("users.txt","r"))==NULL){
        	fprintf(stderr,"Server: errore fopen\n");
       		exit(EXIT_FAILURE);
        }

        buffer[strcspn(buffer,"\n")]='\0';
        printf("Server: client ha scritto %s\n",buffer);

	while(fgets(b,MAX_LINE,f)!=NULL){
        	b[strcspn(b,"\n")]='\0';
                if(strlen(buffer)>0 && strcmp(buffer,b)==0){
			sscanf(b,"%31s",user);
			ret=1;
			break;
		}
        }
        fclose(f);
	
	return ret;
}


int lettura_messaggi(int conn_s, char* uf, char* user){

	FILE* f;
	char buffer[MAX_LINE];

	sem_t* s= open_sem(user);
	sem_wait(s);

	f= fopen(uf,"r");
        if(f!=NULL){

                while(fgets(buffer,MAX_LINE,f)!=NULL) Writeline(conn_s,buffer,strlen(buffer));

                fclose(f);
        }

	sem_post(s);
	sem_close(s);

        strcpy(buffer,"ENDFILE\n");
        Writeline(conn_s,buffer,strlen(buffer));
	return 0;
}


int spedizione_messaggio(int conn_s, char* user){

	char b[MAX_LINE];
	char buffer[MAX_LINE];
	int ok=0;
	FILE* f;
	char udest[32];
	char ud[64];
	char oggetto[MAX_LINE];
	char messaggio[MAX_LINE];

	if(Readline(conn_s,buffer,MAX_LINE)<=0) return -1;

        if((f=fopen("users.txt","r"))==NULL){
        	fprintf(stderr,"Server: errore fopen\n");
                exit(EXIT_FAILURE);
        }

        buffer[strcspn(buffer,"\n")]='\0';
        printf("Server: client ha scritto %s\n",buffer);

        while(fgets(b,MAX_LINE,f)!=NULL){
        	b[strcspn(b," \n")]='\0';
        	if(strlen(buffer)>0 && strcmp(buffer,b)==0){
        		ok=1;
        		strcpy(udest,buffer);
                        break;
                }
        }
        fclose(f);

        if(ok==1){

        	/* Sending the message */

                strcpy(buffer,"SI\n");
              	Writeline(conn_s,buffer,strlen(buffer));

                if(Readline(conn_s,buffer,MAX_LINE)<=0) return -1;
                strcpy(oggetto,buffer);

                if(Readline(conn_s,buffer,MAX_LINE)<=0) return -1;
		strcpy(messaggio,buffer);

		sem_t* s= open_sem(udest);

                snprintf(ud,sizeof(ud),"messaggi_%s.txt",udest);

		sem_wait(s);

                f=fopen(ud,"a");
                if(f != NULL){

                        oggetto[strcspn(oggetto,"\n")]='\0';
                        messaggio[strcspn(messaggio,"\n")]='\0';

                        fprintf(f, "Mittente: %s | Oggetto: %s | Messaggio: %s\n",user,oggetto,messaggio);
                        fflush(f);

                        fclose(f);

			sem_post(s);
			sem_close(s);

                        return 1;
               	}
		else{
			sem_post(s);
			sem_close(s);

                	fprintf(stderr,"Server: errore fopen\n");
                        exit(EXIT_FAILURE);
                }
	}
	else return 0;
}

int cancellazione_messaggio(int conn_s, char* user, char* uf){
	
	char buffer[MAX_LINE];
	int n=0;
	int x;
	FILE* f;
	FILE* fappoggio;
	char out[MAX_LINE];
	char uappoggio[64];
	char* endptr;

	sem_t* s= open_sem(user);
	sem_wait(s);

	f= fopen(uf,"r");
        if(f!=NULL){

                while(fgets(buffer,MAX_LINE,f)!=NULL){
                	n++;
                        snprintf(out,sizeof(out),"%d) %s",n,buffer);
                        Writeline(conn_s,out,strlen(out));
                }

              	fclose(f);
        }

	sem_post(s);

        strcpy(buffer,"ENDFILE\n");
        Writeline(conn_s,buffer,strlen(buffer));

        if(n==0){
		sem_close(s);
		return 2; //caso in cui non sono presenti messaggi;
	}

        if(Readline(conn_s,buffer,MAX_LINE)<=0){
		sem_close(s);
		return -1;
	}

	x= strtol(buffer,&endptr,10);

        if((*endptr!='\0' && *endptr!='\n') || endptr == buffer){
                fprintf(stderr,"Server: messaggio non riconosciuto\n");
		sem_close(s);
		return 0;
        }

        if(x>=1 && x<=n){

		sem_wait(s);

        	f= fopen(uf,"r");
                if(f!=NULL){
                        snprintf(uappoggio,sizeof(uappoggio),"appoggio_%s_%d.txt",user,getpid());
                        fappoggio=fopen(uappoggio,"w");
                        if(fappoggio!=NULL){

                                int i=0;
                                while(fgets(buffer,MAX_LINE,f)!=NULL){
                                	i++;
                                        if(x!=i) fputs(buffer,fappoggio);
                                }
                                fflush(fappoggio);

                                fclose(fappoggio);
                        }
                        else{
				sem_post(s);
				sem_close(s);
                        	fprintf(stderr,"Server: errore fopen\n");
                                exit(EXIT_FAILURE);
                        }

			fclose(f);

                        if(rename(uappoggio,uf)<0){
				sem_post(s);
				sem_close(s);
                        	fprintf(stderr,"Server: errore rename\n");
                                exit(EXIT_FAILURE);
                        }
	
			sem_post(s);
			sem_close(s);

                        return 1;
		}
		sem_post(s);
		sem_close(s);
	}
	sem_close(s);
	return 0;
}

sem_t* open_sem(char* user){

	char name[64];
	snprintf(name,sizeof(name),"/sem_%s",user);

	sem_t* s= sem_open(name,O_CREAT,0644,1);
	if(s==SEM_FAILED){
		fprintf(stderr,"Server: errore apertura semaforo\n");
		exit(EXIT_FAILURE);
	}

	return s;	
}


void inizialize_sem(){

	FILE* f;
	char buffer[MAX_LINE];
	char sem_name[64];

	f=fopen("users.txt","r");
	if(f==NULL){
		fprintf(stderr,"Server: errore fopen\n");
		exit(EXIT_FAILURE);
	}
	
	while(fgets(buffer,MAX_LINE,f)!= NULL){
		buffer[strcspn(buffer," ")]='\0';
		snprintf(sem_name,sizeof(sem_name),"/sem_%s",buffer);
		
		char** sem_tmp= realloc(sem_names,(name_num+1)*sizeof(char*));	
		if(sem_tmp==NULL){
			fprintf(stderr,"Server: errore realloc\n");
        	        exit(EXIT_FAILURE);
	        }
		
		sem_names= sem_tmp;
		sem_names[name_num]= malloc(strlen(sem_name)+1);
		if(sem_names[name_num]==NULL){
		fprintf(stderr,"Server: errore malloc\n");
                        exit(EXIT_FAILURE);
                }

		strcpy(sem_names[name_num],sem_name);
		name_num++;
	}
	
	fclose(f);

}
