#include "S_Barman.h"
#include "S_Produit.c"
#include "S_Ingredient.c"
#include "S_LigneRecette.c"
#include "S_Stock.c"
#include "S_Serveur.c"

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

void *threadBarman(void *arg)
{
    return;
}

void demarrerBarman(T_Barman *b){
    if (b == NULL)
    {
        fprintf(stderr, "Pas de barman\n");
        return;
    }
    pthread_mutex_t barmanMutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_t* barmanThread = malloc(sizeof(pthread_t));
    pthread_create(barmanThread, NULL, threadBarman, &barmanMutex);
    b->thread = *barmanThread;
    b->mutex = barmanMutex;
    b->actif = 1;
}

void arreterBarman(T_Barman *b){
    if (b == NULL)
    {
        fprintf(stderr, "Pas de barman\n");
        return;
    }
    if(b->actif != 0 ){
        fprintf(stderr, "Le barman est toujours actif\n");
        return;
    }
    void* res;
    pthread_join(b->thread, &res);
}

void detruireBarman(T_Barman *b){
        if (b == NULL)
    {
        fprintf(stderr, "Pas de barman\n");
        return;
    }
    free(b->catalogue);
    free(b);
}

int recruterServeurs(T_Barman *b, int nbServeurs){
    if (b == NULL)
    {
        fprintf(stderr, "Pas de barman\n");
        return;
    }else if(nbServeurs < 0){
        fprintf(stderr, "Parametre nbServeurs invalide\n");
        return;
    }
    b->nbServeurs = nbServeurs;
    b->serveurs = (T_Serveur**)malloc(nbServeurs*sizeof(T_Serveur*));
    pthread_t threads[nbServeurs];
    T_Serveur* serveurs[nbServeurs];
    for(int i=0;i<nbServeurs;i++){
        pthread_create(threads[i], NULL, threadBarman, &(b->mutex));
        serveurs[i] = creer_serveur(threads[i]);
    }
    memcpy(b->serveurs,serveurs,nbServeurs*sizeof(T_Serveur*));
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


