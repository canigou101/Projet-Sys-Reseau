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

    T_Table** tables;
    int nbTables;
    pthread_mutex_t mutexTables;      

    T_Connexion* connexions[MAX_CLIENTS];
    int nbConnexions;
    pthread_mutex_t mutexConnexions;   
    pthread_cond_t condVote;            

    T_Log* log;
    
} T_Pub;


T_Pub* creerPub(void);


void boucleAccept(T_Pub* p);

#endif