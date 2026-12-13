#include "S_Serveur.h"
#include "S_Pub.h"
#include "S_Table.h"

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

void *threadServeur(void *arg)
{
    T_Serveur* serveur = arg;
    while(serveur->etat != FIN_SERVICE){
        if(serveur->etat == EN_TRANSMISSION_DE_COMMANDE){
            pthread_mutex_lock(&(serveur->comptoir->mutex));
            deposerCommande(serveur);
            pthread_mutex_unlock(&(serveur->comptoir->mutex));
        }else if (serveur->etat == DISPONIBLE){
            pthread_mutex_lock(&(serveur->comptoir->mutex));
            if(serveur->comptoir->commandesPretes[serveur->id].tete != NULL){
                recupererCommandePrete(serveur);
            }
            pthread_mutex_unlock(&(serveur->comptoir->mutex));          
        }
    }
    return 0;
}

int deplacement(T_Serveur* s, T_Table* t) 
{
    if (t->serveur == NULL) {
        sleep(3);
        t->serveur = s;
        return 0;
    } 
    
    fprintf(stderr, "Il y a déjà un serveur à cette table.");
    return 1;
}

int recevoirAppel(T_Serveur* s, T_Client* c, T_Table* t)
{
    if (s->thread == NULL) 
    {
        return -1;
    }

    if (s->etat != DISPONIBLE) 
    {
        return 0;
    }


    s->etat = EN_PRISE_DE_COMMANDE;
    deplacement(s, t);

    return 1;
}

void detruire_serveur(T_Serveur* serveur) 
{
    if (serveur == NULL) {return;}

    free(serveur);
}

void deposerCommande(T_Serveur* serveur){
    if (serveur==NULL)
    {
        fprintf(stderr,"serveur n'est plus, ou n'a jamais été. Signé déposer commande");
        return;
    }
    serveur->commande->etat = COMMANDE_EN_ATTENTE;
    enfiler(&(serveur->comptoir->commandesDeposees),serveur->commande);
    serveur->etat = DISPONIBLE;
    serveur->commande = NULL;
    return;
}

void recupererCommandePrete(T_Serveur* serveur){
    if (serveur==NULL)
    {
        fprintf(stderr,"serveur n'est plus, ou n'a jamais été. Signé recuperer commande prête");
        exit(EXIT_FAILURE);
    }
    serveur->commande = defiler(&(serveur->comptoir->commandesPretes[serveur->id]));
    serveur->etat = EN_LIVRAISON_DE_COMANDE;
    return;
}

