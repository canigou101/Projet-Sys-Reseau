#include "S_Stock.h"

T_Stock* creerStock(T_LigneRecette* stock){
    if (stock==NULL)
    {
        fprintf(stderr, "pas de ligne de stock dans la création de t_Stock");
        exit(EXIT_FAILURE);
    }
    T_Stock *res = malloc(sizeof(T_Stock));
    if (res==NULL)
    {
        fprintf(stderr, "erreur dans l'allocation de mémoir dans la fonction creerStock");
        exit(EXIT_FAILURE);
    }
    res->ligne= stock;
    res->maillonSuivant=NULL;
    return res;
     
    
}
void AjouterAuStock(T_Stock *courant, T_LigneRecette *ajouter){
    if (ajouter==NULL)
    {
        fprintf(stderr,"TligneRecette vide dans ajouter au stock");
        exit(EXIT_FAILURE);
    }
    
    if (courant==NULL)
    {
        return creerStock(ajouter);
    }
    while (courant->maillonSuivant!=NULL)
    {
        courant=courant->maillonSuivant;
    }
    courant->maillonSuivant=creerStock(ajouter);
}
void afficherStock(T_Stock* s){
    if (s==NULL)
    {
        fprintf(stderr,"pas de stock à afficher");
        return;
    }
    while (s->maillonSuivant!=NULL)
    {
        afficherLigne(s->ligne);
        s=s->maillonSuivant;
    }
    
    
}
T_Stock* libererStock(T_Stock* s){
    
    if(s==NULL)
    {
        fprintf(stderr,"rien à libérer dans libererStock");
        exit(EXIT_FAILURE);
    }
    
    if (s->maillonSuivant==NULL)
    {
        supprimerLigne(s->ligne);
        free(s);
        return NULL;

    }else{
        supprimerLigne(s->ligne);
        T_Stock *tete=s->maillonSuivant;
        free(s);
        return tete;
    }

}