#include "S_Barman.h"
#include "S_Produit.c"
#include "S_Ingredient.c"
#include "S_LigneRecette.c"
#include "S_Stock.c"

T_Barman *creerBarman(T_Stock *stock, T_Produit **catalogue, int nbProduits){
     if (stock == NULL || nbProduits < 0 || *catalogue == NULL)
    {
        fprintf(stderr, "parametres invalides dans creerBarman\n");
        return NULL;
    }
    T_Barman* barman = (T_Barman*)malloc(sizeof(T_Barman));
    if (barman == NULL)
    {
        fprintf(stderr, "Erreur allocation produit\n");
        return NULL;
    }
    barman->stock = creerStock(stock->ligne);
    barman->stock->maillonSuivant = stock ->maillonSuivant;
    barman->catalogue = (T_Produit**)malloc(nbProduits*sizeof(T_Produit*));
    memcpy(barman->catalogue,catalogue,nbProduits*sizeof(T_Produit*));
    barman->nbProduitsCatalogue = nbProduits;
    return barman;
}

void demarrerBarman(T_Barman *b){
    if (b == NULL)
    {
        fprintf(stderr, "Pas de barman\n");
        return;
    }

}

void detruireBarman(T_Barman *b){
    free(b->catalogue);
    free(b);
}

int recruterServeurs(T_Barman *b, int nbServeurs){
    b->nbServeurs = nbServeurs;
    return 0;
}

int main(){
    T_Produit* produit = creerProduit(0,"test", 2,CreerLigne(creerIngredient(0,"test"),1),3);
    T_Produit** produits = &produit;
    T_Barman* barman = creerBarman(creerStock(CreerLigne(creerIngredient(0,"test"),1)),produits, 5);
    printf("%d",barman->nbProduitsCatalogue);
    detruireBarman(barman);
    return 0;
}
