#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "S_Produit.h"

T_Produit* creerProduit(int id, char* nom, int tempsDePrep,
                        T_LigneRecette* recette, int nbIngredients)
{
    if (nom == NULL || nbIngredients < 0 || (nbIngredients > 0 && recette == NULL))
    {
        fprintf(stderr, "parametres invalides dans creerProduit\n");
        return NULL;
    }

    T_Produit* p = malloc(sizeof(T_Produit));
    if (p == NULL)
    {
        fprintf(stderr, "Erreur allocation produit\n");
        return NULL;
    }

    p->nom = malloc(strlen(nom) + 1);
    if (p->nom == NULL)
    {
        fprintf(stderr, "Erreur allocation nom produit\n");
        free(p);
        return NULL;
    }

    p->recette = NULL;
    if (nbIngredients > 0)
    {
        p->recette = malloc(nbIngredients * sizeof(T_LigneRecette));
        if (p->recette == NULL)
        {
            fprintf(stderr, "Erreur allocation recette\n");
            free(p->nom);
            free(p);
            return NULL;
        }
        memcpy(p->recette, recette, nbIngredients * sizeof(T_LigneRecette));
    }

    strcpy(p->nom, nom);
    p->id = id;
    p->tempsDePrep = tempsDePrep;
    p->nbIngredients = nbIngredients;
    return p;
}

void afficherProduit(T_Produit* p)
{
    if (p == NULL) return;
    printf("produit %d : %s (preparation %d s)\n", p->id, p->nom, p->tempsDePrep);
    for (int i = 0; i < p->nbIngredients; i++)
    {
        printf("  ingredient %s x %d\n",
               (p->recette[i]).Ingredient->nom, p->recette[i].quantite);
    }
}

void detruireProduit(T_Produit* p)
{
    if (p == NULL) return;
    free(p->nom);
    free(p->recette);
    free(p);
}