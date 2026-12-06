#ifndef S_PUB_H
#define S_PUB_H

#include <stdio.h>
#include <stdarg.h>
#include <pthread.h>
#include "S_Client.h"
#include "S_Table.h"
#include "S_Serveur.h"
#include "S_Barman.h"
#include "S_Produit.h"
#include "S_Stock.h"

#define PORT_PUB        4242
#define NB_TABLES       10
#define CAPACITE_TABLE  4
#define NB_SERVEURS     3
#define MAX_CLIENTS     64
#define TAILLE_LIGNE    512

/* ---------- Protocole : une ligne texte par message ---------- */
typedef enum E_Commande
{
    CMD_INCONNUE,
    CMD_TABLES,     /* TABLES            -> liste des tables libres */
    CMD_MENU,       /* MENU              -> produits disponibles */
    CMD_JOIN,       /* JOIN <idTable>    -> demande d'installation */
    CMD_LEAVE,      /* LEAVE             -> quitter la table */
    CMD_SAY,        /* SAY <message>     -> chat de la table */
    CMD_CALL,       /* CALL              -> appeler un serveur */
    CMD_ORDER,      /* ORDER <idProduit> -> commander */
    CMD_READY,      /* READY / NOTREADY  -> prêt à commander */
    CMD_VOTE,       /* VOTE YES|NO       -> réponse à une demande d'installation */
    CMD_QUIT        /* QUIT              -> quitter le pub */
} T_Commande_Reseau;

typedef struct S_Message
{
    T_Commande_Reseau commande;
    int argEntier;                  /* idTable, idProduit, vote (1/0)... */
    char argTexte[TAILLE_LIGNE];    /* texte du SAY */
} T_Message;


typedef struct S_Connexion
{
    T_Client* client;
    int socket;
    pthread_t thread;
    int idTable;                    /* -1 si aucune table */
    int pret;                       /* prêt à commander */
    int vote;                       /* -1 pas de vote, 0 refus, 1 accord */
    pthread_mutex_t mutexSocket;    /* un seul écrivain sur la socket */
} T_Connexion;


typedef struct S_Pub
{
    int socketServeur;
    int actif;                     

    T_Table** tables;
    int nbTables;
    pthread_mutex_t mutexTables;    

    T_Connexion* connexions[MAX_CLIENTS];
    int nbConnexions;
    pthread_mutex_t mutexConnexions;

    T_Barman* barman;               
    T_Produit** catalogue;
    int nbProduits;

    FILE* log;
    pthread_mutex_t mutexLog;
} T_Pub;


T_Pub* creerPub(void);            
void demarrerPub(T_Pub* p);        
void boucleAccept(T_Pub* p);       
void arreterPub(T_Pub* p);
void detruirePub(T_Pub* p);

/* ---------- Connexions ---------- */
T_Connexion* ajouterConnexion(T_Pub* p, T_Client* c, int socket);
void retirerConnexion(T_Pub* p, T_Connexion* cn);
void* threadClient(void* arg);      /* arg : struct {T_Pub*, T_Connexion*} ou T_Connexion* */

/* ---------- Réseau / protocole ---------- */
int envoyerLigne(T_Connexion* cn, const char* fmt, ...);
int recevoirLigne(T_Connexion* cn, char* buf, int taille);  /* <=0 : déconnexion */
T_Message parserMessage(const char* ligne);

/* ---------- Tables (verrouillent mutexTables) ---------- */
T_Table* trouverTable(T_Pub* p, int idTable);
int listerTablesLibres(T_Pub* p, int* ids, int max);
int installerClient(T_Pub* p, T_Connexion* cn, int idTable);
void retirerClientTable(T_Pub* p, T_Connexion* cn);



/* ---------- Chat de la table ---------- */
void diffuserTable(T_Pub* p, int idTable, T_Connexion* emetteur, const char* msg);

/* ---------- Interaction avec serveurs et barman ---------- */
void appelerServeur(T_Pub* p, T_Connexion* cn);             /* appelle recevoir_appel() */
void passerCommande(T_Pub* p, T_Connexion* cn, int idProduit);
void envoyerMenu(T_Pub* p, T_Connexion* cn);

/* ---------- Journalisation (horodatée, thread-safe) ---------- */
void logPub(T_Pub* p, const char* fmt, ...);

#endif