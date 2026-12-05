#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "S_Ingredient.h"

T_Ingredient* creerIngredient(int id, char* nom)
{
    if (nom == NULL)
    {
        fprintf(stderr, "Nom d'ingredient invalide\n");
        return NULL;
    }

    T_Ingredient* res = malloc(sizeof(T_Ingredient));
    if (res == NULL)
    {
        fprintf(stderr, "Erreur allocation ingredient\n");
        return NULL;
    }

    res->nom = malloc(strlen(nom) + 1);
    if (res->nom == NULL)
    {
        fprintf(stderr, "Erreur allocation nom ingredient\n");
        free(res);
        return NULL;
    }

    strcpy(res->nom, nom);
    res->id = id;
    return res;
}

void afficherIngredient(T_Ingredient* ceci)
{
    if (ceci == NULL) return;
    printf("ingredient %d : %s\n", ceci->id, ceci->nom);
}

void detruireIngredient(T_Ingredient* ceci)
{
    if (ceci == NULL) return;
    free(ceci->nom);
    free(ceci);
}