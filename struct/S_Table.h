#ifndef S_TABLE_H
#define S_TABLE_H


#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "S_Client.h"
#include "S_Serveur.h"

extern int idIncrT;

typedef enum E_EtatTable
{
    TABLE_LIBRE,             
    TABLE_OCCUPEE,            
    TABLE_ATTENTE_SERVEUR,   
    TABLE_PRISE_COMMANDE,     
    TABLE_COMMANDE_EN_COURS,  
    TABLE_LIVRAISON          
} T_EtatTable;

typedef struct S_Table
{
    int id;
    int capacite;
    T_EtatTable etat;
    T_Client **tabClient;
    T_Serveur* serveur;
}T_Table;

/*
retourne un pointeur sur une struct T_Table de la capacité donnée
*/
T_Table* creerTable(int capacite);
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


void changerEtat(T_Table* t, T_EtatTable nouvelEtat);

/* Permet d'appeler un serveur. Retourne 1 si ça passe pas, 0 si ça passe*/
int appelerServeur(T_Serveur* s);
int deplacement(T_Table* t, T_Serveur* s);

void clients_prets(T_Table* t);
void enregistrer_commandes(T_Serveur* s, T_Table* t);
void quitter_table(T_Table* t);

const char* nomEtat(T_EtatTable e);
#endif