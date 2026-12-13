#ifndef S_MESSAGE_H
#define S_MESSAGE_H
#include "C_Config.h"

typedef enum E_Commande {
    CMD_INCONNUE, CMD_HELLO, CMD_TABLES, CMD_MENU, CMD_JOIN, CMD_LEAVE,
    CMD_SAY, CMD_CALL, CMD_ORDER, CMD_READY, CMD_VOTE, CMD_QUIT
} T_Commande_Reseau;

typedef struct S_Message {
    T_Commande_Reseau commande;
    int argEntier;
    char argTexte[TAILLE_LIGNE];
} T_Message;
#endif