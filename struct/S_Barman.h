#ifndef S_BARMAN_H
#define S_BARMAN_H

#include <pthread.h>

#include "S_Stock.h"
#include "S_Produit.h"
#include "S_Serveur.h"
#include "S_Commande.h"
#include "S_Comptoir.h"

typedef struct S_Barman
{
    pthread_t thread;

    T_Stock* stock;
    T_Produit** catalogue;
    int nbProduitsCatalogue;

    T_Commande* enAttente;
    T_Commande* pretes;

    pthread_cond_t condNouvelleCommande;
    pthread_cond_t condCommandePrete;

    T_Serveur** serveurs;
    int nbServeurs;

    T_Comptoir* comptoir;

    int actif;

} T_Barman;


/* Creation et destruction */
T_Barman* creerBarman(
    T_Stock* stock,
    T_Produit** catalogue,
    int nbProduits
);

void demarrerBarman(T_Barman* b);
void arreterBarman(T_Barman* b);
void detruireBarman(T_Barman* b);


/* Gestion des serveurs */
int recruterServeurs(T_Barman* b, int nbServeurs);
void finService(T_Barman* b);


/* Thread du barman */
void* threadBarman(void* arg);


/* Gestion du stock */
int stockSuffisant(T_Barman* b, T_Produit* p);
void consommerStock(T_Barman* b, T_Produit* p);


/* Gestion des commandes */
void chercherCommande(T_Barman* b);
void preparerCommande(T_Barman* b);
void deposerCommandePrete(T_Barman* b);

#endif