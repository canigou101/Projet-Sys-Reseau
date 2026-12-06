#include "S_Serveur.h"

static int identifiantServeur = 0;

T_Serveur* creer_serveur(pthread_t thread) 
{
    if (!thread) {
        fprintf(stderr, "Thread NULL");
        exit(EXIT_FAILURE);
    }

    T_Serveur* serveur = malloc(sizeof(T_Serveur));

    if (serveur == NULL) {
        fprintf(stderr, "Erreur allocation de serveur");
        exit(EXIT_FAILURE);
    }

    serveur->etat = DISPONIBLE;
    serveur->id = identifiantServeur++;
    serveur->thread = thread;

    return serveur;
}

void detruire_serveur(T_Serveur* serveur) 
{
    if (serveur == NULL) {return;}

    free(serveur);
}