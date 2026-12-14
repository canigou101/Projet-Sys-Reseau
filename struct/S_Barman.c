#include "S_Barman.h"
#include "C_Config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


/* Creation du barman */

T_Barman* creerBarman(
    T_Stock* stock,
    T_Produit** catalogue,
    int nbProduits)
{
    if (stock == NULL ||
        nbProduits < 0 ||
        (nbProduits > 0 && catalogue == NULL))
    {
        fprintf(stderr, "Parametres invalides dans creerBarman\n");
        return NULL;
    }

    T_Barman* b = calloc(1, sizeof(T_Barman));

    if (b == NULL)
        return NULL;

    b->stock = stock;
    b->nbProduitsCatalogue = nbProduits;

    if (nbProduits > 0)
    {
        b->catalogue = malloc(
            nbProduits * sizeof(T_Produit*)
        );

        if (b->catalogue == NULL)
        {
            free(b);
            return NULL;
        }

        memcpy(
            b->catalogue,
            catalogue,
            nbProduits * sizeof(T_Produit*)
        );
    }

    if (pthread_cond_init(&b->condNouvelleCommande, NULL) != 0)
    {
        free(b->catalogue);
        free(b);
        return NULL;
    }

    if (pthread_cond_init(&b->condCommandePrete, NULL) != 0)
    {
        pthread_cond_destroy(&b->condNouvelleCommande);
        free(b->catalogue);
        free(b);
        return NULL;
    }

    b->enAttente = NULL;
    b->pretes = NULL;

    b->serveurs = NULL;
    b->nbServeurs = 0;

    b->comptoir = NULL;
    b->actif = 0;

    return b;
}


/* Trouver un produit dans le catalogue */

static T_Produit* trouverProduit(T_Barman* b, int id)
{
    if (b == NULL)
        return NULL;

    for (int i = 0; i < b->nbProduitsCatalogue; i++)
    {
        if (b->catalogue[i] != NULL &&
            b->catalogue[i]->id == id)
        {
            return b->catalogue[i];
        }
    }

    return NULL;
}


/* Verifier le stock pour un produit */

int stockSuffisant(T_Barman* b, T_Produit* p)
{
    if (b == NULL || p == NULL ||
        p->nbIngredients < 0 ||
        (p->nbIngredients > 0 && p->recette == NULL))
        return 0;

    for (int i = 0; i < p->nbIngredients; i++)
    {
        T_LigneRecette* ligne = &p->recette[i];

        if (ligne->Ingredient == NULL || ligne->quantite < 0)
            return 0;

        long long necessaire = 0;
        long long disponible = 0;

        // Calculate total quantity needed for this specific ingredient
        // This was the original approach but let's be more careful about it
        necessaire = ligne->quantite; // The quantity needed is simply what's in this line

        T_Stock* courant = b->stock;

        while (courant != NULL)
        {
            if (courant->ligne == NULL ||
                courant->ligne->Ingredient == NULL ||
                courant->ligne->quantite < 0)
                return 0;

            if (courant->ligne->Ingredient->id ==
                ligne->Ingredient->id)
            {
                disponible += courant->ligne->quantite;
            }

            courant = courant->maillonSuivant;
        }

        if (disponible < necessaire)
            return 0;
    }

    return 1;
}


/* Consommer les ingredients d'un produit */

void consommerStock(T_Barman* b, T_Produit* p)
{
    if (b == NULL || p == NULL)
        return;

    // Note: stockSuffisant already checked that we have enough stock
    // We don't check it again to avoid double-checking logic issues

    for (int i = 0; i < p->nbIngredients; i++)
    {
        int restant = p->recette[i].quantite;

        T_Stock* courant = b->stock;

        while (courant != NULL && restant > 0)
        {
            if (courant->ligne != NULL &&
                courant->ligne->Ingredient != NULL &&
                courant->ligne->Ingredient->id ==
                p->recette[i].Ingredient->id)
            {
                int disponible = courant->ligne->quantite;

                int quantite = disponible < restant
                             ? disponible
                             : restant;

                // Ensure we don't go below zero
                if (courant->ligne->quantite >= quantite) {
                    courant->ligne->quantite -= quantite;
                    restant -= quantite;
                } else {
                    // This shouldn't happen if stockSuffisant was called correctly
                    break;
                }
            }

            courant = courant->maillonSuivant;
        }
    }
}


/* Verifier le stock pour toute une commande */

static int stockSuffisantCommande(
    T_Barman* b,
    T_Commande* commande)
{
    if (b == NULL || commande == NULL ||
        commande->nbProduits <= 0 ||
        commande->idProduits == NULL)
        return 0;

    for (int i = 0; i < commande->nbProduits; i++)
    {
        T_Produit* produit = trouverProduit(
            b, commande->idProduits[i]
        );

        if (produit == NULL ||
            produit->nbIngredients < 0 ||
            (produit->nbIngredients > 0 &&
             produit->recette == NULL))
            return 0;

        for (int j = 0; j < produit->nbIngredients; j++)
        {
            T_LigneRecette* ligne = &produit->recette[j];

            if (ligne->Ingredient == NULL ||
                ligne->quantite < 0)
                return 0;

            int idIngredient = ligne->Ingredient->id;

            long long necessaire = 0;
            long long disponible = 0;

            for (int k = 0; k < commande->nbProduits; k++)
            {
                T_Produit* autre = trouverProduit(
                    b, commande->idProduits[k]
                );

                if (autre == NULL ||
                    autre->nbIngredients < 0 ||
                    (autre->nbIngredients > 0 &&
                     autre->recette == NULL))
                    return 0;

                for (int m = 0; m < autre->nbIngredients; m++)
                {
                    T_LigneRecette* ingredient =
                        &autre->recette[m];

                    if (ingredient->Ingredient == NULL ||
                        ingredient->quantite < 0)
                        return 0;

                    if (ingredient->Ingredient->id ==
                        idIngredient)
                    {
                        necessaire += ingredient->quantite;
                    }
                }
            }

            T_Stock* courant = b->stock;

            while (courant != NULL)
            {
                if (courant->ligne == NULL ||
                    courant->ligne->Ingredient == NULL ||
                    courant->ligne->quantite < 0)
                    return 0;

                if (courant->ligne->Ingredient->id ==
                    idIngredient)
                {
                    disponible += courant->ligne->quantite;
                }

                courant = courant->maillonSuivant;
            }

            if (disponible < necessaire)
                return 0;
        }
    }

    return 1;
}


/* Recuperer une commande deposee */

void chercherCommande(T_Barman* b)
{
    if (b == NULL || b->comptoir == NULL)
        return;

    /* Mutex du comptoir deja verrouille */

    b->enAttente = defiler(
        &b->comptoir->commandesDeposees
    );

    if (b->enAttente != NULL)
    {
        printf("Barman : commande %d recue\n",
               b->enAttente->id);
    }
}


/* Preparer une commande */

void preparerCommande(T_Barman* b)
{
    if (b == NULL || b->enAttente == NULL)
        return;

    T_Commande* commande = b->enAttente;

    if (!stockSuffisantCommande(b, commande))
    {
        fprintf(stderr,
                "Barman : stock insuffisant commande %d\n",
                commande->id);

        /*
         * Refus a transmettre au serveur lors
         * de l'integration du protocole.
         */

        detruireCommande(commande);
        b->enAttente = NULL;
        return;
    }

    int tempsTotal = 0;

    commande->etat = COMMANDE_EN_PREPARATION;

    printf("Barman : preparation commande %d\n",
           commande->id);

    for (int i = 0; i < commande->nbProduits; i++)
    {
        T_Produit* produit = trouverProduit(
            b, commande->idProduits[i]
        );

        consommerStock(b, produit);

        tempsTotal += produit->tempsDePrep;
    }

    if (tempsTotal > 0)
        sleep((unsigned int)tempsTotal);

    commande->etat = COMMANDE_PRETE;

    b->pretes = commande;
    b->enAttente = NULL;

    printf("Barman : commande %d terminee\n",
           commande->id);
}


/* Deposer la commande prete pour le bon serveur */

void deposerCommandePrete(T_Barman* b)
{
    if (b == NULL ||
        b->comptoir == NULL ||
        b->pretes == NULL)
        return;

    T_Commande* commande = b->pretes;

    int idServeur = commande->idServeur;

    if (idServeur < 0 ||
        idServeur >= b->nbServeurs ||
        idServeur >= NB_SERVEURS ||
        b->serveurs == NULL ||
        b->serveurs[idServeur] == NULL)
    {
        fprintf(stderr,
                "Barman : serveur invalide commande %d\n",
                commande->id);
        return;
    }

    T_Serveur* serveur = b->serveurs[idServeur];

    /* Mutex du comptoir deja verrouille */

    enfiler(
        &b->comptoir->commandesPretes[idServeur],
        commande
    );

    pthread_cond_broadcast(
    &b->comptoir->condCommandePrete
    );
    
    b->pretes = NULL;

    printf("Barman : commande %d prete pour serveur %d\n",
           commande->id, idServeur);

    pthread_mutex_lock(&serveur->mutex);

    pthread_cond_signal(&serveur->cond);

    pthread_mutex_unlock(&serveur->mutex);
}


/* Thread principal du barman */

void* threadBarman(void* arg)
{
    T_Barman* b = (T_Barman*)arg;

    if (b == NULL || b->comptoir == NULL)
        return NULL;

    T_Comptoir* c = b->comptoir;

    pthread_mutex_lock(&c->mutex);

    while (b->actif)
    {
        while (b->actif &&
               c->commandesDeposees.tete == NULL)
        {
            pthread_cond_wait(
                &c->condNouvelleCommande,
                &c->mutex
            );
        }

        if (!b->actif)
            break;

        chercherCommande(b);

        pthread_mutex_unlock(&c->mutex);

        if (b->enAttente != NULL)
        {
            preparerCommande(b);
        }

        pthread_mutex_lock(&c->mutex);

        if (b->pretes != NULL)
        {
            deposerCommandePrete(b);
        }
    }

    pthread_mutex_unlock(&c->mutex);

    printf("Barman : fin du service\n");

    return NULL;
}


/* Demarrer le barman */

void demarrerBarman(T_Barman* b)
{
    if (b == NULL || b->comptoir == NULL)
    {
        fprintf(stderr, "Impossible de demarrer le barman\n");
        return;
    }

    pthread_mutex_lock(&b->comptoir->mutex);

    if (b->actif)
    {
        pthread_mutex_unlock(&b->comptoir->mutex);
        return;
    }

    b->actif = 1;

    pthread_mutex_unlock(&b->comptoir->mutex);

    if (pthread_create(
            &b->thread,
            NULL,
            threadBarman,
            b) != 0)
    {
        fprintf(stderr, "Erreur creation thread barman\n");

        pthread_mutex_lock(&b->comptoir->mutex);
        b->actif = 0;
        pthread_mutex_unlock(&b->comptoir->mutex);
    }
}


/* Arreter le barman */

void arreterBarman(T_Barman* b)
{
    if (b == NULL || b->comptoir == NULL)
        return;

    pthread_mutex_lock(&b->comptoir->mutex);

    if (!b->actif)
    {
        pthread_mutex_unlock(&b->comptoir->mutex);
        return;
    }

    b->actif = 0;

    pthread_cond_broadcast(
        &b->comptoir->condNouvelleCommande
    );

    pthread_mutex_unlock(&b->comptoir->mutex);

    pthread_join(b->thread, NULL);
}


/* Reserver le tableau des serveurs */

int recruterServeurs(T_Barman* b, int nbServeurs)
{
    if (b == NULL || nbServeurs <= 0 ||
        nbServeurs > NB_SERVEURS)
        return -1;

    T_Serveur** serveurs = calloc(
        nbServeurs,
        sizeof(T_Serveur*)
    );

    if (serveurs == NULL)
        return -1;

    free(b->serveurs);

    b->serveurs = serveurs;
    b->nbServeurs = nbServeurs;

    return 0;
}


/* Fin du service */

void finService(T_Barman* b)
{
    if (b == NULL)
        return;

    arreterBarman(b);
}


/* Destruction du barman */

void detruireBarman(T_Barman* b)
{
    if (b == NULL)
        return;

    if (b->actif)
    {
        fprintf(stderr,
                "Arreter le barman avant destruction\n");
        return;
    }

    pthread_cond_destroy(&b->condNouvelleCommande);
    pthread_cond_destroy(&b->condCommandePrete);

    free(b->catalogue);
    free(b->serveurs);

   

    free(b);
}