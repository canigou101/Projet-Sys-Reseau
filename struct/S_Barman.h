#ifndef S_BARMAN_H
#define S_BARMAN_H

#include <pthread.h>
#include "S_Stock.h"
#include "S_Produit.h"
#include "S_Serveur.h"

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

/* File de commandes (FIFO) */
typedef struct S_FileCommandes
{
    T_Commande* tete;
    T_Commande* queue;
} T_FileCommandes;

typedef struct S_Barman
{
    pthread_t thread;

    T_Stock* stock;             /* modifié uniquement par le thread barman */
    T_Produit** catalogue;      /* produits disponibles */
    int nbProduitsCatalogue;

    T_FileCommandes enAttente;  /* déposées par les serveurs */
    T_FileCommandes pretes;     /* récupérées par les serveurs */

    pthread_mutex_t mutex;              /* protège les deux files */
    pthread_cond_t condNouvelleCommande;/* réveille le barman */
    pthread_cond_t condCommandePrete;   /* réveille les serveurs */

    T_Serveur** serveurs;       /* serveurs recrutés au démarrage */
    int nbServeurs;

    int actif;                  /* 0 => arrêt du thread */
} T_Barman;


T_Barman* creerBarman(T_Stock* stock, T_Produit** catalogue, int nbProduits);
void demarrerBarman(T_Barman* b);   
void arreterBarman(T_Barman* b);    
void detruireBarman(T_Barman* b);


int recruterServeurs(T_Barman* b, int nbServeurs);


T_Commande* creerCommande(int idTable, int idServeur, int* idProduits, int nbProduits);
void detruireCommande(T_Commande* c);
void deposerCommande(T_Barman* b, T_Commande* c);         
T_Commande* recupererCommandePrete(T_Barman* b, int idServeur); 


void* threadBarman(void* arg);
int stockSuffisant(T_Barman* b, T_Produit* p);          
void consommerStock(T_Barman* b, T_Produit* p);           
void preparerCommande(T_Barman* b, T_Commande* c);       


void enfiler(T_FileCommandes* f, T_Commande* c);
T_Commande* defiler(T_FileCommandes* f);

#endif