#ifndef S_BARMAN_H
#define S_BARMAN_H


#include <pthread.h>
#include "S_Stock.h"
#include "S_Produit.h"
#include "S_Serveur.h"
#include "S_Commande.h"
#include "S_Comptoir.h"
#include "S_Produit.c"
#include "S_Ingredient.c"
#include "S_LigneRecette.c"
#include "S_Stock.c"
#include "S_Serveur.c"


typedef struct S_Barman
{
    pthread_t thread;

    T_Stock* stock;             /* modifié uniquement par le thread barman */
    T_Produit** catalogue;      /* produits disponibles */
    int nbProduitsCatalogue;

    T_Commande* enAttente;  /* déposées par les serveurs */
    T_Commande* pretes;     /* récupérées par les serveurs */

    pthread_cond_t condNouvelleCommande;/* réveille le barman */
    pthread_cond_t condCommandePrete;   /* réveille les serveurs */

    T_Serveur** serveurs;       /* serveurs recrutés au démarrage */
    int nbServeurs;

    T_Comptoir* comptoir;

    int actif;                  /* 0 => arrêt du thread */
}T_Barman;


T_Barman* creerBarman(T_Stock* stock, T_Produit** catalogue, int nbProduits);
void demarrerBarman(T_Barman* b);   
void arreterBarman(T_Barman* b);    
void detruireBarman(T_Barman* b);


int recruterServeurs(T_Barman* b, int nbServeurs);




void* threadBarman(void* arg);
int stockSuffisant(T_Barman* b, T_Produit* p);          
void consommerStock(T_Barman* b, T_Produit* p); 

void chercherCommande(T_Barman *b);
void preparerCommande(T_Barman *b);
void deposerCommandePrete(T_Barman *b);


void enfiler(T_FileCommandes* f, T_Commande* c);
T_Commande* defiler(T_FileCommandes* f);

#endif