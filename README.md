# tesina_SO
/* compilazione del codice */
gcc -Wall tcpServer(1).c helper.c -pthread -o server
gcc -Wall tcpClient(1).c helper.c -o client
