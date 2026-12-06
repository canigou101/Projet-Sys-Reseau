opt = -c -Wall -Wextra
objets=obj/
client=Client/
serv=Serv/

all : mainServ.exe mainClient.exe

mainServ.exe : mainServ.o
	gcc -o mainServ.exe mainServ.o

mainClient.exe : mainClient.o
	gcc -o mainClient.exe mainClient.o

mainServ.o : ${serv}mainServ.c
	gcc ${opt} ${serv}mainServ.c

mainClient.o : ${client}mainClient.c
	gcc ${opt} ${client}mainClient.c


clean :
	rm *.o *.exe