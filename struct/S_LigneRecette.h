#ifndef S_LIGNERECETTE
#define S_LIGNERECETTE

#include "S_Ingredient.h"

typedef struct S_LigneRecette
{
    T_Ingredient* Ingredient;
    int quantite;
} T_LigneRecette;


/*retourne un pointeur d'une ligne de recette */
T_LigneRecette* CreerLigne(T_Ingredient* ingredient ,int quantite );
/*affiche une ligne de recette, depuis un pointeur passé en parametre*/
void afficherLigne(T_LigneRecette* l);
/*libère la mémoire d'un pointeur de ligne de recette*/
void supprimerLigne(T_LigneRecette* l);




#endif