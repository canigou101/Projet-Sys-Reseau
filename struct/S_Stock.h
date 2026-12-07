#ifndef T_STOCK_H 
#define T_STOCK_H

#include "S_LigneRecette.h"

typedef struct S_Stock
{
    T_LigneRecette* ligne;
    struct S_Stock *maillonSuivant;
}T_Stock;

/*crée un premier maillon de Stock qui contient une ligne de recette*/
T_Stock* creerStock(T_LigneRecette* stock);
/*ajoute un maillon à la suite du premier maillon , Liste chainé, File */
T_Stock* AjouterAuStock(T_Stock *courant, T_LigneRecette *ajouter);
/*à partir d'un maillon affiche un maillon du stock*/
void afficherStock(T_Stock* s);
/*redonne la mémoire d'un maillon et rechaine correctement la liste*/
T_Stock* libererStock(T_Stock* s);
#endif 