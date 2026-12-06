#include "S_LigneRecette.h"

T_LigneRecette* CreerLigne(T_Ingredient* ingredient ,int quantite ){
    T_LigneRecette* res =malloc(sizeof(T_LigneRecette));
    if (quantite<0)
    {
        fprintf(stderr, "mauvaise quantité indiqué");
        exit(EXIT_FAILURE);
    }
    if (ingredient==NULL){
        fprintf(stderr, "mauvais ingrédient indiqué");
        exit(EXIT_FAILURE);
    }
    if (res==NULL)
    {
        fprintf(stderr , "allocation de la mémoire pour ligne de recette");
        exit( EXIT_FAILURE);
    }
    res->Ingredient= ingredient;
    res->quantite= quantite;
    return res ; 
     
}
void afficherLigne(T_LigneRecette* l){
    if (l==NULL){
        fprintf(stderr," afficher ligne, mauvais arguemnt");
        return;
    }
    afficherIngredient(l->Ingredient);
    printf("en quantitée : %d", l->quantite);
}

void supprimerLigne(T_LigneRecette* l){
    if (l==NULL)
    {
        fprintf(stderr , "suprimer ligne, ligne = NULL");
        return;
    }
    detruireIngredient(l->Ingredient);
    free(l) ;
}