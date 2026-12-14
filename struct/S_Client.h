#ifndef S_CLIENT_H
#define S_CLIENT_H

#include "S_Serveur.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

extern int incrId;

typedef struct S_Client
{
    int id ;
    char* nom; 
}T_Client;

/*
crée un client et renvoie un pointeur sur une structure client
*/
T_Client* creerClient(char* nom);
/*
affiche un client
*/
void afficherClient(T_Client* c);
/*libère la mémoire d'un client*/
void detruireClient(T_Client* c);
/* Permet d'appeler un serveur. Retourne 1 si ça passe pas, 0 si ça passe*/
int appelerServeur(T_Client* c, T_Serveur* s);

#endif