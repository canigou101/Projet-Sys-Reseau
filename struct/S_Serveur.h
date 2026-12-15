#ifndef S_SERVEUR_H
#define S_SERVEUR_H

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>git 

#include "S_Comptoir.h"
#include "S_Connexion.h"

/* Declaration anticipee pour eviter les inclusions circulaires */
struct S_Pub;
typedef struct S_Pub T_Pub;

enum etatServeur
{
    DISPONIBLE,
    EN_PRISE_DE_COMMANDE,
    EN_TRANSMISSION_DE_COMMANDE,
    EN_LIVRAISON_DE_COMANDE,
    FIN_SERVICE
};

typedef struct S_Serveur
{
    int id;

    T_Commande* commande;
    T_Comptoir* comptoir;
    T_Pub* pub;

    pthread_t thread;
    enum etatServeur etat;

    int idTable;

    pthread_mutex_t mutex;
    pthread_cond_t cond;

} T_Serveur;


/* Creation et destruction */

T_Serveur* creer_serveur(
    int id,
    T_Comptoir* comptoir,
    T_Pub* pub
);

void detruire_serveur(T_Serveur* serveur);


/* Thread principal */

void* threadServeur(void* arg);


/* Gestion des appels */

int recevoirAppel(T_Serveur* s, int idTable);


/* Gestion des commandes */

int enregistrerCommande(
    T_Serveur* s,
    T_Commande* commande
);

void deposerCommande(T_Serveur* s);

void recupererCommandePrete(T_Serveur* s);

void livrer_commandes(T_Serveur* s);


/* Arret */

void terminerServiceServeur(T_Serveur* s);


/* Connexion avec le pub */

void connecterServeurs(
    T_Serveur** serveurs,
    int nbServeurs
);

void fonctionAppelServeur(
    T_Pub* p,
    T_Connexion* cn
);

int fonctionCommandeServeur(
    T_Pub* p,
    T_Connexion* cn,
    int idProduit
);

#endif
