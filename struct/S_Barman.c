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
    T_Barman* barman = arg;
    while(barman->actif != 0){
        pthread_mutex_lock(barman->mutex);
        preparerCommande(barman);
        pthread_mutex_unlock(barman->mutex);
    }
    arreterBarman(barman);
    return;
}

int stockSuffisant(T_Barman *b, T_Produit *p){
    T_Stock* courantB =(T_Stock*)malloc(sizeof(T_Stock));
    courantB = b->stock;
    while(courantB != NULL){
        for(int i=0;i<p->nbIngredients;i++){
            if(p->recette[i].Ingredient->id == courantB->ligne->Ingredient->id){
                if(p->recette[i].quantite > courantB->ligne->quantite){
                    return 1;
                };
            }
        }
    }
    return 0;
}

void consommerStock(T_Barman *b, T_Produit *p){
    T_Stock* courantB =(T_Stock*)malloc(sizeof(T_Stock));
    courantB = b->stock;
    while(courantB != NULL){
        for(int i=0;i<p->nbIngredients;i++){
            if(p->recette[i].Ingredient->id == courantB->ligne->Ingredient->id){
                courantB->ligne->quantite -= p->recette[i].quantite;
            }
        }
    }   
}

void demarrerBarman(T_Barman *b){
    if (b == NULL)
    {
        fprintf(stderr, "Pas de barman\n");
        return;
    }
    int i = recruterServeurs(b,2);
    pthread_mutex_t barmanMutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_t* barmanThread = malloc(sizeof(pthread_t));
    pthread_create(barmanThread, NULL, threadBarman, b);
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
    detruireBarman(b);
    return;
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
        serveurs[i]->id = i;
    }
    memcpy(b->serveurs,serveurs,nbServeurs*sizeof(T_Serveur*));
    return 0;
}

T_Commande *creerCommande(int idTable, int idServeur, int *idProduits, int nbProduits){
    T_Commande* commande = (T_Commande*)malloc(sizeof(T_Commande));
    commande->idTable =idTable;
    commande->idServeur = idServeur;
    commande->idProduits = idProduits;
    commande->nbProduits = nbProduits;
    commande->suivant = NULL;
    return commande;
}

void detruireCommande(T_Commande *c){
    free(c);
}

void deposerCommande(T_Barman *b, T_Commande *c){
    c->etat = COMMANDE_EN_ATTENTE;
    int i = 0;
    T_Commande* courant = (T_Commande*)malloc(sizeof(T_Commande));
    courant = b->enAttente.tete;
    enfiler(&(b->enAttente),c);
    return;
}

T_Commande *recupererCommandePrete(T_Barman *b, int idServeur){
    T_Commande* commande = defiler(&(b->pretes));
    return commande;
}

void preparerCommande(T_Barman *b){
    T_Commande* commande = defiler(b->enAttente.tete);
    T_Stock* stockBase = (T_Stock*)malloc(sizeof(T_Stock));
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

void enfiler(T_FileCommandes *f, T_Commande *c){
    c->id = f->queue->id + 1;
    f->queue->suivant = c;
    f->queue = c;
    return;
}

T_Commande *defiler(T_FileCommandes *f)
{
    if(f == NULL){
        fprintf(stderr, "File de commandes déjà vide\n");
        return;
    }
    T_Commande* commandeRetiree = f->tete;
    f->tete = f->tete->suivant;
    return commandeRetiree;
}

int main(){
    T_Produit* produit = creerProduit(0,"test", 2,CreerLigne(creerIngredient(0,"test"),1),3);
    T_Produit** produits = &produit;
    T_Barman* barman = creerBarman(creerStock(CreerLigne(creerIngredient(0,"test"),1)),produits, 5);
    printf("%d",barman->nbProduitsCatalogue);

    detruireBarman(barman);
    return 0;
}


