#ifndef T_STOCK_H 
#define T_STOCK_H

#include "S_LigneRecette.h"

typedef struct S_Stock
{
    T_LigneRecette** tab;

}T_Stock;


T_Stock* creerStock(T_LigneRecette** stock);

void libererStock(T_Stock* t);
#endif 