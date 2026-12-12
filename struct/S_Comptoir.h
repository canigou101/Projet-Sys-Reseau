#ifndef S_COMPTOIR_H
#define S_COMPTOIR_H

#include "S_Commande.h"
#include <pthread.h>


typedef struct S_Comptoir{
    pthread_mutex_t mutex; 
    T_FileCommandes commandesDeposees;
    T_FileCommandes* commandesPretes;
}T_Comptoir;



#endif