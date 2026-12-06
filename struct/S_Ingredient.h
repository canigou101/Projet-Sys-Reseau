#ifndef S_INGREDIENT_H
#define S_INGREDIENT_H

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct S_Ingredient
{
    int id;
    char* nom;
} T_Ingredient;

/* crée un ingrédient (copie le nom), renvoie NULL en cas d'erreur */
T_Ingredient* creerIngredient(int id, char* nom);

/* affiche un ingrédient */
void afficherIngredient(T_Ingredient* i);

/* libère un ingrédient */
void detruireIngredient(T_Ingredient* i);

#endif