#ifndef S_COMMANDE_H
#define S_COMMANDE_H

#include "S_Stock.h"
#include "S_Produit.h"
#include "S_Serveur.h"
#include "S_Barman.h"

typedef enum E_EtatCommande
{
    COMMANDE_EN_ATTENTE,
    COMMANDE_EN_PREPARATION,
    COMMANDE_PRETE,
    COMMANDE_LIVREE
} T_EtatCommande;


/* Une commande = tous les produits d'une table, notée par un serveur */
typedef struct S_Commande
{
    int id;
    int idTable;
    int idServeur;              /* serveur qui doit la livrer */
    int* idProduits;            /* un id de produit par consommation */
    int nbProduits;
    T_EtatCommande etat;
    struct S_Commande* suivant; /* chaînage dans une file */
} T_Commande;


T_Commande* creerCommande(int idTable, int idServeur, int* idProduits, int nbProduits);
void detruireCommande(T_Commande* c);
void deposerCommande(T_Barman* b, T_Commande* c);         
T_Commande* recupererCommandePrete(T_Barman* b, int idServeur); 

#endif