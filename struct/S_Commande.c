
#include "S_Commande.h"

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

void deposerCommande(T_Barman *b, T_Commande *c){
    if (b==NULL)
    {
        fprintf(stderr,"barman n'est plus, ou n'a jamais été. Signé déposer commande");
        return;
    }
    if (c==NULL)
    {
        fprintf(stderr,"la commande n'est plus, ou n'a jamais été. Signé déposer commande");
        return;
    }
    c->etat = COMMANDE_EN_ATTENTE;
    int i = 0;
    T_Commande* courant = (T_Commande*)malloc(sizeof(T_Commande));
    courant = b->enAttente.tete;
    enfiler(&(b->enAttente),c);
    return;
}

T_Commande *recupererCommandePrete(T_Barman *b, int idServeur){
    if (b==NULL)
    {
        fprintf(stderr,"barman n'est plus, ou n'a jamais été. Signé recuperer commande prête");
        exit(EXIT_FAILURE);
    }
    T_Commande* commande = defiler(&(b->pretes));
    return commande;
}

void preparerCommande(T_Barman *b){
    if (b==NULL)
    {
        fprintf(stderr,"barman n'est plus, ou n'a jamais été. Signé recuperer commande prête");
        return;
    }
    
    T_Commande* commande = defiler(b->enAttente.tete);
    T_Stock* stockBase = (T_Stock*)malloc(sizeof(T_Stock));
    if (stockBase==NULL)
    {
        fprintf(stderr,"le stock n'est plus ou n'a jamais été. Signé preparerCommande ");
        return;
    }
    
    memcpy(stockBase,b->stock,sizeof(T_Stock));
    for(int j = 0; j<commande->nbProduits;j++){
        for(int k =0; k<b->nbProduitsCatalogue;k++){
            if(commande->idProduits[j] == b->catalogue[k]->id){
                if(stockSuffisant(b,b->catalogue[k]) == 0){
                    consommerStock(b,b->catalogue[k]);
                }else{
                    memcpy(b->stock,stockBase,sizeof(T_Stock));
                    enfiler(b,commande);
                    fprintf(stderr, "L'un des produits n'est plus en stock\n");
                    return;
                }
            }
        }
    }
    commande->etat = COMMANDE_EN_PREPARATION;
    int tempsTotal =0;
    for(int i = 0; i<b->nbProduitsCatalogue;i++){
        tempsTotal += b->catalogue[i]->tempsDePrep;
    }
    sleep(tempsTotal);
    commande->etat = COMMANDE_PRETE;
    enfiler(&(b->pretes),commande);
    if(b->enAttente.tete == NULL){
        b->actif = 0;
    }
}
