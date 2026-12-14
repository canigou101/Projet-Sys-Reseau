opt = -c -Wall -Wextra
objets=obj/
client=Client/
serv=Serv/

all : mainServ.exe mainClient.exe clean

mainServ.exe : mainServ.o S_Pub.o S_Salle.o S_Reseau.o S_Log.o S_Client.o S_Table.o S_Serveur.o S_Commande.o
	gcc -o mainServ.exe mainServ.o S_Pub.o S_Salle.o S_Reseau.o S_Log.o S_Client.o S_Table.o  S_Serveur.o S_Commande.o

mainClient.exe : mainClient.o S_Pub.o S_Salle.o S_Reseau.o S_Log.o S_Client.o S_Table.o S_Serveur.o S_Commande.o
	gcc -o mainClient.exe mainClient.o S_Pub.o S_Salle.o S_Reseau.o S_Log.o S_Client.o S_Table.o S_Serveur.o S_Commande.o

mainServ.o : ${serv}mainServ.c
	gcc ${opt} ${serv}mainServ.c

mainClient.o : ${client}mainClient.c
	gcc ${opt} ${client}mainClient.c

S_Pub.o: Struct/S_Pub.c 
	gcc -c Struct/S_Pub.c 

S_Salle.o: Struct/S_Salle.c 
	gcc -c Struct/S_Salle.c

S_Reseau.o: Struct/S_Reseau.c 
	gcc -c Struct/S_Reseau.c

S_Log.o: Struct/S_Log.c 
	gcc -c Struct/S_Log.c

S_Client.o: Struct/S_Client.c 
	gcc -c Struct/S_Client.c

S_Table.o: Struct/S_Table.c 
	gcc -c Struct/S_Table.c 

S_Serveur.o: Struct/S_Serveur.c 
	gcc -c Struct/S_Serveur.c 

S_Commande.o: Struct/S_Commande.c 
	gcc -c Struct/S_Commande.c  

clean :
	rm *.o