#ifndef S_MESSAGE_H
#define S_MESSAGE_H


#include "C_Config.h"

typedef struct S_Message
{
    T_Commande_Reseau commande;
    int argEntier;                  /* idTable, idProduit, vote (1/0)... */
    char argTexte[TAILLE_LIGNE];    /* texte du SAY */
} T_Message;

#endif
