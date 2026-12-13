#ifndef S_SALLE_H
#define S_SALLE_H

#include "S_Pub.h"


T_Table* trouverTable(T_Pub* p, int id);


void diffuserTable(T_Pub* p, int idTable, T_Connexion* emetteur, const char* fmt, ...);


void envoyerTables(T_Pub* p, T_Connexion* cn);


void quitterTable(T_Pub* p, T_Connexion* cn);


int asseoir(T_Pub* p, T_Connexion* cn, int idTable);


int demanderVote(T_Pub* p, T_Connexion* cn, int idTable);


void traiterJoin(T_Pub* p, T_Connexion* cn, int idTable);

#endif