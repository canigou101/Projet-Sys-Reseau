#ifndef S_COMPTOIR_H
#define S_COMPTOIR_H

#include "S_Commande.h"
#include "C_Config.h"

#include <pthread.h>
#include <stdlib.h>

typedef struct S_Comptoir
{
    pthread_mutex_t mutex;

    pthread_cond_t condNouvelleCommande;
    pthread_cond_t condCommandePrete;

    T_FileCommandes commandesDeposees;
    T_FileCommandes* commandesPretes;

} T_Comptoir;


static inline T_Comptoir* creerComptoir(void)
{
    T_Comptoir* c = calloc(1, sizeof(T_Comptoir));

    if (c == NULL)
        return NULL;

    if (pthread_mutex_init(&c->mutex, NULL) != 0)
    {
        free(c);
        return NULL;
    }

    if (pthread_cond_init(&c->condNouvelleCommande, NULL) != 0)
    {
        pthread_mutex_destroy(&c->mutex);
        free(c);
        return NULL;
    }

    if (pthread_cond_init(&c->condCommandePrete, NULL) != 0)
    {
        pthread_cond_destroy(&c->condNouvelleCommande);
        pthread_mutex_destroy(&c->mutex);
        free(c);
        return NULL;
    }

    c->commandesPretes = calloc(
        NB_SERVEURS,
        sizeof(T_FileCommandes)
    );

    if (c->commandesPretes == NULL)
    {
        pthread_cond_destroy(&c->condCommandePrete);
        pthread_cond_destroy(&c->condNouvelleCommande);
        pthread_mutex_destroy(&c->mutex);
        free(c);
        return NULL;
    }

    return c;
}


static inline void detruireComptoir(T_Comptoir* c)
{
    if (c == NULL)
        return;

    /* Arreter les threads et vider les files avant destruction. */

    pthread_cond_destroy(&c->condNouvelleCommande);
    pthread_cond_destroy(&c->condCommandePrete);

    pthread_mutex_destroy(&c->mutex);

    free(c->commandesPretes);
    free(c);
}

#endif