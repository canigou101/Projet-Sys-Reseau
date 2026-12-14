#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "S_Pub.h"
#include "S_Salle.h"
#include "S_Reseau.h"


typedef struct
{
    T_Pub* pub;
    T_Connexion* cn;
} T_ArgClient;



T_Pub* creerPub(void)
{
    T_Pub* p = calloc(1, sizeof(T_Pub));
    if (p == NULL)
    {
        fprintf(stderr, "Erreur allocation pub\n");
        return NULL;
    }

    pthread_mutex_init(&p->mutexTables, NULL);
    pthread_mutex_init(&p->mutexConnexions, NULL);
    pthread_cond_init(&p->condVote, NULL);

    p->log = logOuvrir("pub.log");

   
    p->nbTables = NB_TABLES;
    p->tables = malloc(NB_TABLES * sizeof(T_Table*));
    if (p->tables == NULL)
    {
        fprintf(stderr, "Erreur allocation tables\n");
        return NULL;
    }
    for (int i = 0; i < NB_TABLES; i++)
        p->tables[i] = creerTable(CAPACITE_TABLE);

    
    p->socketServeur = socket(AF_INET, SOCK_STREAM, 0);
    if (p->socketServeur < 0)
    {
        perror("socket");
        return NULL;
    }

    int opt = 1;
    setsockopt(p->socketServeur, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in adr;
    memset(&adr, 0, sizeof(adr));
    adr.sin_family = AF_INET;
    adr.sin_addr.s_addr = INADDR_ANY;
    adr.sin_port = htons(PORT_PUB);

    if (bind(p->socketServeur, (struct sockaddr*)&adr, sizeof(adr)) < 0)
    {
        perror("bind");
        return NULL;
    }
    if (listen(p->socketServeur, 10) < 0)
    {
        perror("listen");
        return NULL;
    }

    logEcrire(p->log, "Pub cree : %d tables de %d places, port %d",
              NB_TABLES, CAPACITE_TABLE, PORT_PUB);
    return p;
}



static void* threadClient(void* arg)
{
    T_Pub* p = ((T_ArgClient*)arg)->pub;
    T_Connexion* cn = ((T_ArgClient*)arg)->cn;
    free(arg);

    char ligne[TAILLE_LIGNE];
    int fin = 0;
    logEcrire(p->log, "Nouvelle connexion (socket %d)", cn->socket);

    while (!fin && recevoirLigne(cn, ligne, sizeof(ligne)) >= 0)
    {
        T_Message m = parserMessage(ligne);

        if (cn->client == NULL && m.commande != CMD_HELLO && m.commande != CMD_QUIT)
        {
            envoyerLigne(cn, "ERR faire HELLO <nom> d'abord");
            continue;
        }

        switch (m.commande)
        {
        case CMD_HELLO:
            if (cn->client != NULL)
            {
                envoyerLigne(cn, "ERR deja identifie");
                break;
            }
            cn->client = creerClient(m.argTexte);
            envoyerLigne(cn, "OK");
            logEcrire(p->log, "HELLO %s", m.argTexte);
            break;

        case CMD_TABLES:
            envoyerTables(p, cn);
            break;

        case CMD_MENU:
            envoyerLigne(cn, "MENU 0:Biere 1:Cola 2:Cafe 3:Vin");
            break;

        case CMD_JOIN:
            traiterJoin(p, cn, m.argEntier);
            break;

        case CMD_VOTE:
            pthread_mutex_lock(&p->mutexConnexions);
            cn->vote = m.argEntier;
            pthread_cond_broadcast(&p->condVote);
            pthread_mutex_unlock(&p->mutexConnexions);
            break;

        case CMD_LEAVE:
            if (cn->idTable == -1) envoyerLigne(cn, "ERR pas a une table");
            else { quitterTable(p, cn); envoyerLigne(cn, "OK"); }
            break;

        case CMD_SAY:
            if (cn->idTable == -1) envoyerLigne(cn, "ERR pas a une table");
            else diffuserTable(p, cn->idTable, cn, "MSG %s %s",
                               cn->client->nom, m.argTexte);
            break;

        case CMD_READY:
            cn->pret = m.argEntier;
            envoyerLigne(cn, "OK");
            break;

        case CMD_CALL:
{
    if (cn->idTable == -1)
    {
        envoyerLigne(cn, "ERR pas a une table");
        break;
    }

    if (p->surAppel == NULL)
    {
        envoyerLigne(cn, "ERR aucun serveur disponible");
        break;
    }

    p->surAppel(p, cn);

    break;
}

case CMD_ORDER:
{
    if (cn->idTable == -1)
    {
        envoyerLigne(cn, "ERR pas a une table");
        break;
    }

    if (p->surCommande == NULL)
    {
        envoyerLigne(cn, "ERR commande indisponible");
        break;
    }

    int resultat = p->surCommande(
        p,
        cn,
        m.argEntier
    );

    if (resultat == 1)
    {
        envoyerLigne(cn, "OK");
    }
    else
    {
        envoyerLigne(cn, "ERR commande refusee");
    }

    break;
}

        case CMD_QUIT:
            envoyerLigne(cn, "OK");
            fin = 1;
            break;

        default:
            envoyerLigne(cn, "ERR commande inconnue");
            break;
        }
    }

    
    if (cn->client != NULL) quitterTable(p, cn);

    pthread_mutex_lock(&p->mutexConnexions);
    for (int i = 0; i < p->nbConnexions; i++)
    {
        if (p->connexions[i] == cn)
        {
            p->connexions[i] = p->connexions[--p->nbConnexions];
            break;
        }
    }
    pthread_cond_broadcast(&p->condVote);
    pthread_mutex_unlock(&p->mutexConnexions);

    logEcrire(p->log, "Deconnexion %s", cn->client ? cn->client->nom : "(anonyme)");
    close(cn->socket);
    detruireClient(cn->client);             
    pthread_mutex_destroy(&cn->mutexSocket);
    free(cn);
    return NULL;
}



void boucleAccept(T_Pub* p)
{
    while (1)
    {
        int s = accept(p->socketServeur, NULL, NULL);
        if (s < 0)
        {
            if (errno == EINTR) continue;
            perror("accept");
            break;
        }

        T_Connexion* cn = calloc(1, sizeof(T_Connexion));
        if (cn == NULL)
        {
            close(s);
            continue;
        }
        cn->socket = s;
        cn->idTable = -1;
        cn->vote = -1;
        pthread_mutex_init(&cn->mutexSocket, NULL);

        pthread_mutex_lock(&p->mutexConnexions);
        if (p->nbConnexions >= MAX_CLIENTS)
        {
            pthread_mutex_unlock(&p->mutexConnexions);
            envoyerLigne(cn, "ERR pub complet");
            close(s);
            pthread_mutex_destroy(&cn->mutexSocket);
            free(cn);
            continue;
        }
        p->connexions[p->nbConnexions++] = cn;
        pthread_mutex_unlock(&p->mutexConnexions);

        T_ArgClient* a = malloc(sizeof(T_ArgClient));
        if (a == NULL)
        {
            /* échec d'allocation : on retire la connexion et on ferme */
            pthread_mutex_lock(&p->mutexConnexions);
            for (int i = 0; i < p->nbConnexions; i++)
                if (p->connexions[i] == cn)
                {
                    p->connexions[i] = p->connexions[--p->nbConnexions];
                    break;
                }
            pthread_mutex_unlock(&p->mutexConnexions);
            close(s);
            pthread_mutex_destroy(&cn->mutexSocket);
            free(cn);
            continue;
        }
        a->pub = p;
        a->cn = cn;
        pthread_create(&cn->thread, NULL, threadClient, a);
        pthread_detach(cn->thread);
    }
}

