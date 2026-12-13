#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "S_Salle.h"
#include "S_Reseau.h"

T_Table* trouverTable(T_Pub* p, int id)
{
    for (int i = 0; i < p->nbTables; i++)
        if (p->tables[i]->id == id) return p->tables[i];
    return NULL;
}

void diffuserTable(T_Pub* p, int idTable, T_Connexion* emetteur,
                   const char* fmt, ...)
{
    char msg[TAILLE_LIGNE];
    va_list args;
    va_start(args, fmt);
    vsnprintf(msg, sizeof(msg), fmt, args);
    va_end(args);

    pthread_mutex_lock(&p->mutexConnexions);
    for (int i = 0; i < p->nbConnexions; i++)
    {
        T_Connexion* c = p->connexions[i];
        if (c != emetteur && c->idTable == idTable)
            envoyerLigne(c, "%s", msg);
    }
    pthread_mutex_unlock(&p->mutexConnexions);
}

void envoyerTables(T_Pub* p, T_Connexion* cn)
{
    char buf[TAILLE_LIGNE] = "TABLES";

    pthread_mutex_lock(&p->mutexTables);
    for (int i = 0; i < p->nbTables; i++)
    {
        int libres = placeRestantes(p->tables[i]);
        if (libres > 0)
        {
            size_t l = strlen(buf);
            snprintf(buf + l, sizeof(buf) - l, " %d(%d)",
                     p->tables[i]->id, libres);
        }
    }
    pthread_mutex_unlock(&p->mutexTables);

    envoyerLigne(cn, "%s", buf);       
}

void quitterTable(T_Pub* p, T_Connexion* cn)
{
    int id = cn->idTable;
    if (id == -1) return;

    pthread_mutex_lock(&p->mutexTables);
    T_Table* t = trouverTable(p, id);
    if (t != NULL)
    {
        for (int i = 0; i < t->capacite; i++)
            if (t->tabClient[i] == cn->client) t->tabClient[i] = NULL;
        if (placeRestantes(t) == t->capacite) changerEtat(t, TABLE_LIBRE);
    }
    pthread_mutex_unlock(&p->mutexTables);

    pthread_mutex_lock(&p->mutexConnexions);
    cn->idTable = -1;
    cn->pret = 0;
    pthread_cond_broadcast(&p->condVote);   
    pthread_mutex_unlock(&p->mutexConnexions);

    diffuserTable(p, id, cn, "LEFT %s", cn->client->nom);
    logEcrire(p->log, "%s quitte la table %d", cn->client->nom, id);
}

int asseoir(T_Pub* p, T_Connexion* cn, int idTable)
{
    pthread_mutex_lock(&p->mutexTables);
    T_Table* t = trouverTable(p, idTable);
    int r = (t == NULL || ajouterClient(t, cn->client) != 0) ? -1 : 0;
    pthread_mutex_unlock(&p->mutexTables);
    if (r != 0) return -1;

    pthread_mutex_lock(&p->mutexConnexions);
    cn->idTable = idTable;
    cn->vote = -1;
    pthread_mutex_unlock(&p->mutexConnexions);
    return 0;
}

int demanderVote(T_Pub* p, T_Connexion* cn, int idTable)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += 15;

    pthread_mutex_lock(&p->mutexConnexions);
    for (int i = 0; i < p->nbConnexions; i++)
    {
        T_Connexion* c = p->connexions[i];
        if (c->idTable == idTable)
        {
            c->vote = -1;
            envoyerLigne(c, "JOINREQ %s", cn->client->nom);
        }
    }

    int res;
    while (1)
    {
        int attente = 0;
        res = 1;
        for (int i = 0; i < p->nbConnexions; i++)
        {
            T_Connexion* c = p->connexions[i];
            if (c->idTable != idTable) continue;
            if (c->vote == 0) res = 0;
            else if (c->vote == -1) attente = 1;
        }
        if (res == 0 || !attente) break;
        if (pthread_cond_timedwait(&p->condVote, &p->mutexConnexions, &ts) != 0)
            break;                         
    }
    pthread_mutex_unlock(&p->mutexConnexions);
    return res;
}

void traiterJoin(T_Pub* p, T_Connexion* cn, int idTable)
{
    if (cn->idTable != -1)
    {
        envoyerLigne(cn, "ERR deja a une table");
        return;
    }

    pthread_mutex_lock(&p->mutexTables);
    T_Table* t = trouverTable(p, idTable);
    int existe = (t != NULL);
    int libres = existe ? placeRestantes(t) : 0;
    int vide   = existe && libres == t->capacite;
    pthread_mutex_unlock(&p->mutexTables);

    if (!existe)     { envoyerLigne(cn, "ERR table inconnue"); return; }
    if (libres == 0) { envoyerLigne(cn, "ERR table pleine");   return; }

    if (!vide && !demanderVote(p, cn, idTable))
    {
        envoyerLigne(cn, "ERR refuse par la table");
        logEcrire(p->log, "%s refuse a la table %d", cn->client->nom, idTable);
        return;
    }

    if (asseoir(p, cn, idTable) != 0)
    {
        envoyerLigne(cn, "ERR table pleine");
        return;
    }
    envoyerLigne(cn, "OK");
    diffuserTable(p, idTable, cn, "JOINED %s", cn->client->nom);
    logEcrire(p->log, "%s s'installe a la table %d", cn->client->nom, idTable);
}