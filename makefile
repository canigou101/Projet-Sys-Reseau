opt = -c -Wall -Wextra -pthread
objets = obj/
client = Client/
serv = Serv/

all : mainServ.exe mainClient.exe clean


mainServ.exe : mainServ.o S_Pub.o S_Salle.o S_Reseau.o S_Log.o S_Client.o S_Table.o S_Serveur.o S_Commande.o S_Barman.o S_Stock.o S_Produit.o S_Ingredient.o S_LigneRecette.o
	gcc -pthread -o mainServ.exe mainServ.o S_Pub.o S_Salle.o S_Reseau.o S_Log.o S_Client.o S_Table.o S_Serveur.o S_Commande.o S_Barman.o S_Stock.o S_Produit.o S_Ingredient.o S_LigneRecette.o


mainClient.exe : mainClient.o S_Reseau.o S_Log.o
	gcc -pthread -o mainClient.exe mainClient.o S_Reseau.o S_Log.o


mainServ.o : ${serv}mainServ.c
	gcc ${opt} ${serv}mainServ.c


mainClient.o : ${client}mainClient.c
	gcc ${opt} ${client}mainClient.c


S_Pub.o : Struct/S_Pub.c
	gcc ${opt} Struct/S_Pub.c


S_Salle.o : Struct/S_Salle.c
	gcc ${opt} Struct/S_Salle.c


S_Reseau.o : Struct/S_Reseau.c
	gcc ${opt} Struct/S_Reseau.c


S_Log.o : Struct/S_Log.c
	gcc ${opt} Struct/S_Log.c


S_Client.o : Struct/S_Client.c
	gcc ${opt} Struct/S_Client.c


S_Table.o : Struct/S_Table.c
	gcc ${opt} Struct/S_Table.c


S_Serveur.o : Struct/S_Serveur.c
	gcc ${opt} Struct/S_Serveur.c


S_Commande.o : Struct/S_Commande.c
	gcc ${opt} Struct/S_Commande.c


S_Barman.o : Struct/S_Barman.c
	gcc ${opt} Struct/S_Barman.c


S_Stock.o : Struct/S_Stock.c
	gcc ${opt} Struct/S_Stock.c


S_Produit.o : Struct/S_Produit.c
	gcc ${opt} Struct/S_Produit.c


S_Ingredient.o : Struct/S_Ingredient.c
	gcc ${opt} Struct/S_Ingredient.c


S_LigneRecette.o : Struct/S_LigneRecette.c
	gcc ${opt} Struct/S_LigneRecette.c


clean :
	rm -f *.o