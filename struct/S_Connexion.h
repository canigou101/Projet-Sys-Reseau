#ifndef S_CONNEXION_H
#define S_CONNEXION_H

#include <pthread.h>
#include "S_Client.h"

typedef struct S_Connexion
{
    T_Client* client;
    int socket;
    pthread_t thread;
    int idTable;                    /* -1 si aucune table */
    int pret;                       /* prêt à commander */
    int vote;                       /* -1 pas de vote, 0 refus, 1 accord */
    pthread_mutex_t mutexSocket;    /* un seul écrivain sur la socket */
} T_Connexion;

#endif