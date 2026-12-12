
#include "S_Commande.h"
#include "S_Stock.h"
#include <stdio.h>
#include <stdlib.h>

T_Commande *creerCommande(int idTable, int idServeur, int *idProduits, int nbProduits){
    T_Commande* commande = (T_Commande*)malloc(sizeof(T_Commande));
    if(commande==NULL){
        fprintf(stderr, "erreur dans l'allocation de mémoire dans creerCommande");
        exit(EXIT_FAILURE);
    }
    commande->idTable =idTable;
    commande->idServeur = idServeur;
    commande->idProduits = idProduits;
    commande->nbProduits = nbProduits;
    commande->suivant = NULL;
    return commande;
}


void detruireCommande(T_Commande *c){
    if (c==NULL)
    {
        fprintf(stderr,"dans detruireCommande, pointeur à libérer est Null");
        return;
    }
    
    free(c);
}


