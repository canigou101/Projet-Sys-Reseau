#ifndef S_TABLE_H
#define S_TABLE_H


#include <stdlib.h>
#include <stdio.h>
#include "S_Client.h"
#define TailleTable 4 

extern int idIncrT;


typedef struct S_Table
{
    int id;
    T_Client *tabClient [TailleTable];

}T_Table;

/*
retourne un pointeur sur une struct T_Table
*/
T_Table* creerTable();
/*
donne le nombre de places restantes
*/
int placeRestantes(T_Table* c);
/*
ajoute un client si il reste de la place à la table 
return 0 si succès et 1 si plus de place
*/
int ajouterClient(T_Table* maTable, T_Client* monClient);

void sortirClient(T_Table* maTable, T_Client* monClient);

void detruireTable(T_Table *t);
#endif