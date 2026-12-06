#ifndef T_STOCK_H 
#define T_STOCK_H

#include "S_LigneRecette.h"

typedef struct S_Stock
{
    T_LigneRecette* ligne;
    struct S_Stock *maillonSuivant;
    
    
    
}T_Stock;


T_Stock* creerStock(T_LigneRecette* stock);
T_Stock* AjouterAuStock(T_Stock *courant, T_LigneRecette *ajouter);
void afficherStock(T_Stock* s);
T_Stock* libererStock(T_Stock* s);
#endif 