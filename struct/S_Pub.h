#ifndef S_PUB_H
#define S_PUB_H

#include <stdio.h>
#include <pthread.h>

#include "C_Config.h"
#include "S_Client.h"
#include "S_Table.h"
#include "S_Connexion.h"
#include "S_Message.h"
#include "S_Log.h"


typedef struct S_Pub
{
    int socketServeur;

    /* Gestion des tables */
    T_Table** tables;
    int nbTables;
    pthread_mutex_t mutexTables;

    /* Gestion des connexions */
    T_Connexion* connexions[MAX_CLIENTS];
    int nbConnexions;
    pthread_mutex_t mutexConnexions;
    pthread_cond_t condVote;

    /* Liaison avec les serveurs */

    void (*surAppel)(
        struct S_Pub* p,
        T_Connexion* cn
    );

    int (*surCommande)(
        struct S_Pub* p,
        T_Connexion* cn,
        int idProduit
    );

    /* Journalisation */
    T_Log* log;

} T_Pub;


/* Creation du pub */
T_Pub* creerPub(void);


/* Boucle principale des connexions */
void boucleAccept(T_Pub* p);


#endif