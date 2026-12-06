#ifndef S_LIGNERECETTE
#define S_LIGNERECETTE

#include "S_Ingredient.h"

typedef struct S_LigneRecette
{
    T_Ingredient* Ingredient;  
    int quantite;      
} T_LigneRecette;

T_LigneRecette* CreerLigne(T_Ingredient* ingredient ,int quantite );
void afficherLigne(T_LigneRecette* l);
void supprimerLigne(T_LigneRecette* l);




#endif