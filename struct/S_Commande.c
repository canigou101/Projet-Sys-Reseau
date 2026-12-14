
#include "S_Commande.h"
#include "S_Stock.h"
#include <stdio.h>
#include <stdlib.h>

int idCommandeGlob=0;

T_Commande *creerCommande(int idTable, int idServeur, int *idProduits, int nbProduits){
    T_Commande* commande = (T_Commande*)malloc(sizeof(T_Commande));
    if(commande==NULL){
        fprintf(stderr, "erreur dans l'allocation de mémoire dans creerCommande");
        exit(EXIT_FAILURE);
    }
    commande->id=idCommandeGlob++;
    commande->idTable =idTable;
    commande->idServeur = idServeur;
    commande->idProduits = idProduits;
    commande->nbProduits = nbProduits;
    commande->suivant = NULL;
    return commande;
}

void enfiler(T_FileCommandes *f, T_Commande *c){
    if (f == NULL || c == NULL) {
        return;
    }

    if (f->queue == NULL) {
        // First command in the queue
        f->tete = c;
        f->queue = c;
        c->id = 0;
    } else {
        c->id = f->queue->id + 1;
        f->queue->suivant = c;
        f->queue = c;
    }
    return;
}

T_Commande *defiler(T_FileCommandes *f)
{
    if(f == NULL){
        fprintf(stderr, "File de commandes déjà vide\n");
        return NULL;
    }

    if (f->tete == NULL) {
        return NULL;
    }

    T_Commande* commandeRetiree = f->tete;
    f->tete = f->tete->suivant;

    // If the queue becomes empty, update queue pointer
    if (f->tete == NULL) {
        f->queue = NULL;
    }

    return commandeRetiree;
}


void detruireCommande(T_Commande *c){
    if (c==NULL)
    {
        fprintf(stderr,"dans detruireCommande, pointeur à libérer est Null");
        return;
    }
    
    free(c);
}


