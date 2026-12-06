#include <string.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "S_Pub.h"

/* argument passé au thread de chaque client */
typedef struct
{
    T_Pub* pub;
    T_Connexion* cn;
} T_ArgClient;

/* ================= Journalisation ================= */

void logPub(T_Pub* p, const char* fmt, ...)
{
    if (p == NULL || p->log == NULL) return;

    char horodatage[32];
    time_t t = time(NULL);
    struct tm tmv;
    localtime_r(&t, &tmv);
    strftime(horodatage, sizeof(horodatage), "%Y-%m-%d %H:%M:%S", &tmv);

    pthread_mutex_lock(&p->mutexLog);
    fprintf(p->log, "[%s] ", horodatage);
    va_list args;
    va_start(args, fmt);
    vfprintf(p->log, fmt, args);
    va_end(args);
    fprintf(p->log, "\n");
    fflush(p->log);
    pthread_mutex_unlock(&p->mutexLog);
}

/* ================= Réseau / protocole ================= */

int envoyerLigne(T_Connexion* cn, const char* fmt, ...)
{
    char buf[TAILLE_LIGNE + 2];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(buf, TAILLE_LIGNE, fmt, args);
    va_end(args);
    if (n < 0) return -1;
    if (n > TAILLE_LIGNE - 1) n = TAILLE_LIGNE - 1;
    buf[n++] = '\n';

    pthread_mutex_lock(&cn->mutexSocket);
    int envoye = 0;
    while (envoye < n)
    {
        ssize_t r = send(cn->socket, buf + envoye, n - envoye, MSG_NOSIGNAL);
        if (r <= 0)
        {
            pthread_mutex_unlock(&cn->mutexSocket);
            return -1;
        }
        envoye += (int)r;
    }
    pthread_mutex_unlock(&cn->mutexSocket);
    return 0;
}

int recevoirLigne(T_Connexion* cn, char* buf, int taille)
{
    int i = 0;
    while (i < taille - 1)
    {
        char c;
        ssize_t r = recv(cn->socket, &c, 1, 0);
        if (r <= 0) return -1;          /* déconnexion ou erreur */
        if (c == '\n') break;
        if (c != '\r') buf[i++] = c;
    }
    buf[i] = '\0';
    return i;
}

T_Message parserMessage(const char* ligne)
{
    T_Message m;
    m.commande = CMD_INCONNUE;
    m.argEntier = 0;
    m.argTexte[0] = '\0';

    if (strcmp(ligne, "TABLES") == 0)          m.commande = CMD_TABLES;
    else if (strcmp(ligne, "MENU") == 0)       m.commande = CMD_MENU;
    else if (strcmp(ligne, "LEAVE") == 0)      m.commande = CMD_LEAVE;
    else if (strcmp(ligne, "CALL") == 0)       m.commande = CMD_CALL;
    else if (strcmp(ligne, "QUIT") == 0)       m.commande = CMD_QUIT;
    else if (strcmp(ligne, "READY") == 0)      { m.commande = CMD_READY; m.argEntier = 1; }
    else if (strcmp(ligne, "NOTREADY") == 0)   { m.commande = CMD_READY; m.argEntier = 0; }
    else if (sscanf(ligne, "JOIN %d", &m.argEntier) == 1)   m.commande = CMD_JOIN;
    else if (sscanf(ligne, "ORDER %d", &m.argEntier) == 1)  m.commande = CMD_ORDER;
    else if (strncmp(ligne, "SAY ", 4) == 0)
    {
        m.commande = CMD_SAY;
        strncpy(m.argTexte, ligne + 4, TAILLE_LIGNE - 1);
        m.argTexte[TAILLE_LIGNE - 1] = '\0';
    }
    return m;
}

/* ================= Création / destruction ================= */

/* Catalogue et stock de démonstration */
static void initialiserCatalogue(T_Pub* p, T_Stock** stock)
{
    const char* noms[] = {"Biere", "Cola", "Cafe", "Vin"};
    int temps[] = {2, 1, 3, 2};
    p->nbProduits = 4;
    p->catalogue = malloc(p->nbProduits * sizeof(T_Produit*));
    *stock = NULL;

    for (int i = 0; i < p->nbProduits; i++)
    {
        /* un ingrédient par produit, quantité 1 par consommation */
        T_Ingredient* ing = creerIngredient(i, (char*)noms[i]);
        T_LigneRecette* ligne = CreerLigne(ing, 1);
        p->catalogue[i] = creerProduit(i, (char*)noms[i], temps[i], ligne, 1);

        /* stock initial : 50 unités de chaque ingrédient */
        T_Ingredient* ingStock = creerIngredient(i, (char*)noms[i]);
        *stock = AjouterAuStock(*stock, CreerLigne(ingStock, 50));
        free(ligne);   /* creerProduit a copié la ligne */
    }
}

T_Pub* creerPub(void)
{
    T_Pub* p = malloc(sizeof(T_Pub));
    if (p == NULL)
    {
        fprintf(stderr, "Erreur allocation pub\n");
        return NULL;
    }
    memset(p, 0, sizeof(T_Pub));
    p->socketServeur = -1;
    p->actif = 1;

    pthread_mutex_init(&p->mutexTables, NULL);
    pthread_mutex_init(&p->mutexConnexions, NULL);
    pthread_mutex_init(&p->mutexLog, NULL);

    p->log = fopen("pub.log", "a");

    /* tables */
    p->nbTables = NB_TABLES;
    p->tables = malloc(NB_TABLES * sizeof(T_Table*));
    for (int i = 0; i < NB_TABLES; i++)
        p->tables[i] = creerTable(CAPACITE_TABLE);

    /* catalogue, stock, barman, serveurs */
    T_Stock* stock = NULL;
    initialiserCatalogue(p, &stock);
    p->barman = creerBarman(stock, p->catalogue, p->nbProduits);
    if (p->barman == NULL)
    {
        fprintf(stderr, "Erreur creation barman\n");
        return NULL;
    }
    recruterServeurs(p->barman, NB_SERVEURS);

    logPub(p, "Pub cree : %d tables de %d places, %d serveurs",
           NB_TABLES, CAPACITE_TABLE, NB_SERVEURS);
    return p;
}

void demarrerPub(T_Pub* p)
{
    p->socketServeur = socket(AF_INET, SOCK_STREAM, 0);
    if (p->socketServeur < 0)
    {
        perror("socket");
        exit(EXIT_FAILURE);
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
        exit(EXIT_FAILURE);
    }
    if (listen(p->socketServeur, 10) < 0)
    {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    demarrerBarman(p->barman);
    logPub(p, "Pub en ecoute sur le port %d", PORT_PUB);
    printf("Pub en ecoute sur le port %d...\n", PORT_PUB);
}

void boucleAccept(T_Pub* p)
{
    while (p->actif)
    {
        struct sockaddr_in adrClient;
        socklen_t taille = sizeof(adrClient);
        int sock = accept(p->socketServeur, (struct sockaddr*)&adrClient, &taille);
        if (sock < 0)
        {
            if (!p->actif) break;
            if (errno == EINTR) continue;
            perror("accept");
            continue;
        }

        T_Client* client = creerClient("anonyme");
        T_Connexion* cn = ajouterConnexion(p, client, sock);
        if (cn == NULL)
        {
            const char* msg = "ERR pub complet\n";
            send(sock, msg, strlen(msg), MSG_NOSIGNAL);
            close(sock);
            detruireClient(client);
            continue;
        }

        logPub(p, "Connexion client %d (%s)", client->id,
               inet_ntoa(adrClient.sin_addr));

        T_ArgClient* arg = malloc(sizeof(T_ArgClient));
        arg->pub = p;
        arg->cn = cn;
        pthread_create(&cn->thread, NULL, threadClient, arg);
        pthread_detach(cn->thread);
    }
}

void arreterPub(T_Pub* p)
{
    if (p == NULL) return;
    p->actif = 0;
    if (p->socketServeur >= 0)
    {
        shutdown(p->socketServeur, SHUT_RDWR);
        close(p->socketServeur);
        p->socketServeur = -1;
    }
    arreterBarman(p->barman);
    logPub(p, "Arret du pub");
}

void detruirePub(T_Pub* p)
{
    if (p == NULL) return;

    for (int i = 0; i < p->nbTables; i++)
        detruireTable(p->tables[i]);
    free(p->tables);

    for (int i = 0; i < p->nbProduits; i++)
        detruireProduit(p->catalogue[i]);
    free(p->catalogue);

    detruireBarman(p->barman);

    if (p->log) fclose(p->log);
    pthread_mutex_destroy(&p->mutexTables);
    pthread_mutex_destroy(&p->mutexConnexions);
    pthread_mutex_destroy(&p->mutexLog);
    free(p);
}

/* ================= Connexions ================= */

T_Connexion* ajouterConnexion(T_Pub* p, T_Client* c, int socket)
{
    T_Connexion* cn = malloc(sizeof(T_Connexion));
    if (cn == NULL) return NULL;
    cn->client = c;
    cn->socket = socket;
    cn->idTable = -1;
    cn->pret = 0;
    pthread_mutex_init(&cn->mutexSocket, NULL);

    pthread_mutex_lock(&p->mutexConnexions);
    int place = -1;
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        if (p->connexions[i] == NULL) { place = i; break; }
    }
    if (place < 0)
    {
        pthread_mutex_unlock(&p->mutexConnexions);
        pthread_mutex_destroy(&cn->mutexSocket);
        free(cn);
        return NULL;
    }
    p->connexions[place] = cn;
    p->nbConnexions++;
    pthread_mutex_unlock(&p->mutexConnexions);
    return cn;
}

void retirerConnexion(T_Pub* p, T_Connexion* cn)
{
    pthread_mutex_lock(&p->mutexConnexions);
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        if (p->connexions[i] == cn)
        {
            p->connexions[i] = NULL;
            p->nbConnexions--;
            break;
        }
    }
    pthread_mutex_unlock(&p->mutexConnexions);

    close(cn->socket);
    detruireClient(cn->client);
    pthread_mutex_destroy(&cn->mutexSocket);
    free(cn);
}

/* ================= Tables ================= */

/* à appeler avec mutexTables déjà verrouillé si la cohérence l'exige */
T_Table* trouverTable(T_Pub* p, int idTable)
{
    for (int i = 0; i < p->nbTables; i++)
    {
        if (p->tables[i]->id == idTable) return p->tables[i];
    }
    return NULL;
}

int listerTablesLibres(T_Pub* p, int* ids, int max)
{
    int n = 0;
    pthread_mutex_lock(&p->mutexTables);
    for (int i = 0; i < p->nbTables && n < max; i++)
    {
        if (placeRestantes(p->tables[i]) > 0)
            ids[n++] = p->tables[i]->id;
    }
    pthread_mutex_unlock(&p->mutexTables);
    return n;
}

int installerClient(T_Pub* p, T_Connexion* cn, int idTable)
{
    int res = 1;
    pthread_mutex_lock(&p->mutexTables);
    T_Table* t = trouverTable(p, idTable);
    if (t != NULL && cn->idTable < 0 && ajouterClient(t, cn->client) == 0)
    {
        cn->idTable = idTable;
        cn->pret = 0;
        res = 0;
    }
    pthread_mutex_unlock(&p->mutexTables);
    return res;
}

void retirerClientTable(T_Pub* p, T_Connexion* cn)
{
    pthread_mutex_lock(&p->mutexTables);
    if (cn->idTable >= 0)
    {
        T_Table* t = trouverTable(p, cn->idTable);
        if (t != NULL)
        {
            /* on n'utilise pas sortirClient : il détruit le client,
               or la connexion en a encore besoin */
            for (int i = 0; i < t->capacite; i++)
            {
                if (t->tabClient[i] == cn->client)
                {
                    t->tabClient[i] = NULL;
                    break;
                }
            }
            if (placeRestantes(t) == t->capacite)
                changerEtat(t, TABLE_LIBRE);
        }
        cn->idTable = -1;
        cn->pret = 0;
    }
    pthread_mutex_unlock(&p->mutexTables);
}

/* ================= Chat ================= */

void diffuserTable(T_Pub* p, int idTable, T_Connexion* emetteur, const char* msg)
{
    char nom[64] = "?";
    if (emetteur != NULL)
    {
        strncpy(nom, emetteur->client->nom, sizeof(nom) - 1);
        nom[sizeof(nom) - 1] = '\0';
    }

    pthread_mutex_lock(&p->mutexConnexions);
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        T_Connexion* c = p->connexions[i];
        if (c != NULL && c->idTable == idTable && c != emetteur)
            envoyerLigne(c, "MSG %s %s", nom, msg);
    }
    pthread_mutex_unlock(&p->mutexConnexions);
}

/* ================= Serveurs et barman ================= */

void envoyerMenu(T_Pub* p, T_Connexion* cn)
{
    for (int i = 0; i < p->nbProduits; i++)
    {
        T_Produit* pr = p->catalogue[i];
        envoyerLigne(cn, "PRODUIT %d %s %d", pr->id, pr->nom, pr->tempsDePrep);
    }
    envoyerLigne(cn, "FIN_MENU");
}

void appelerServeur(T_Pub* p, T_Connexion* cn)
{
    if (cn->idTable < 0)
    {
        envoyerLigne(cn, "ERR vous n'etes a aucune table");
        return;
    }

    pthread_mutex_lock(&p->mutexTables);
    T_Table* t = trouverTable(p, cn->idTable);
    if (t != NULL) changerEtat(t, TABLE_ATTENTE_SERVEUR);
    pthread_mutex_unlock(&p->mutexTables);

    recevoir_appel(cn->client);
    logPub(p, "Client %d appelle un serveur (table %d)", cn->client->id, cn->idTable);
    envoyerLigne(cn, "OK serveur appele");
}

void passerCommande(T_Pub* p, T_Connexion* cn, int idProduit)
{
    if (cn->idTable < 0)
    {
        envoyerLigne(cn, "ERR vous n'etes a aucune table");
        return;
    }
    if (idProduit < 0 || idProduit >= p->nbProduits)
    {
        envoyerLigne(cn, "ERR produit inconnu");
        return;
    }

    /* hypothèse : creerCommande copie le tableau d'ids ; idServeur = -1 (non affecté) */
    int ids[1] = { idProduit };
    T_Commande* c = creerCommande(cn->idTable, -1, ids, 1);
    deposerCommande(p->barman, c);

    pthread_mutex_lock(&p->mutexTables);
    T_Table* t = trouverTable(p, cn->idTable);
    if (t != NULL) changerEtat(t, TABLE_COMMANDE_EN_COURS);
    pthread_mutex_unlock(&p->mutexTables);

    logPub(p, "Client %d commande le produit %d (table %d)",
           cn->client->id, idProduit, cn->idTable);
    envoyerLigne(cn, "OK commande enregistree");
}

/* ================= Thread d'un client ================= */

void* threadClient(void* arg)
{
    T_ArgClient* a = (T_ArgClient*)arg;
    T_Pub* p = a->pub;
    T_Connexion* cn = a->cn;
    free(a);

    char ligne[TAILLE_LIGNE];
    envoyerLigne(cn, "BIENVENUE client %d", cn->client->id);

    while (p->actif && recevoirLigne(cn, ligne, sizeof(ligne)) >= 0)
    {
        T_Message m = parserMessage(ligne);

        switch (m.commande)
        {
            case CMD_TABLES:
            {
                int ids[NB_TABLES];
                int n = listerTablesLibres(p, ids, NB_TABLES);
                for (int i = 0; i < n; i++)
                    envoyerLigne(cn, "TABLE %d", ids[i]);
                envoyerLigne(cn, "FIN_TABLES");
                break;
            }
            case CMD_MENU:
                envoyerMenu(p, cn);
                break;
            case CMD_JOIN:
                if (installerClient(p, cn, m.argEntier) == 0)
                {
                    logPub(p, "Client %d installe a la table %d",
                           cn->client->id, m.argEntier);
                    envoyerLigne(cn, "OK table %d", m.argEntier);
                    diffuserTable(p, m.argEntier, cn, "vient de s'installer");
                }
                else
                    envoyerLigne(cn, "ERR impossible de rejoindre la table");
                break;
            case CMD_LEAVE:
            {
                int ancienne = cn->idTable;
                if (ancienne < 0)
                {
                    envoyerLigne(cn, "ERR vous n'etes a aucune table");
                    break;
                }
                retirerClientTable(p, cn);
                diffuserTable(p, ancienne, cn, "a quitte la table");
                logPub(p, "Client %d quitte la table %d", cn->client->id, ancienne);
                envoyerLigne(cn, "OK table quittee");
                break;
            }
            case CMD_SAY:
                if (cn->idTable < 0)
                    envoyerLigne(cn, "ERR vous n'etes a aucune table");
                else
                    diffuserTable(p, cn->idTable, cn, m.argTexte);
                break;
            case CMD_CALL:
                appelerServeur(p, cn);
                break;
            case CMD_ORDER:
                passerCommande(p, cn, m.argEntier);
                break;
            case CMD_READY:
                cn->pret = m.argEntier;
                envoyerLigne(cn, "OK");
                break;
            case CMD_QUIT:
                envoyerLigne(cn, "AU REVOIR");
                goto fin;
            default:
                envoyerLigne(cn, "ERR commande inconnue");
                break;
        }
    }

fin:
    {
        int ancienne = cn->idTable;
        retirerClientTable(p, cn);
        if (ancienne >= 0)
            diffuserTable(p, ancienne, cn, "a quitte la table");
        logPub(p, "Deconnexion client %d", cn->client->id);
        retirerConnexion(p, cn);
    }
    return NULL;
}