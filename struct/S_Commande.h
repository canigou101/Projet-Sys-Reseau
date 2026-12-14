#ifndef S_COMMANDE_H
#define S_COMMANDE_H

extern int idCommandeGlob;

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


T_Commande* creerCommande(int idTable, int idServeur, int* idProduits, int nbProduits);
void detruireCommande(T_Commande* c);
void enfiler(T_FileCommandes* f, T_Commande* c);
T_Commande* defiler(T_FileCommandes* f);

#endif