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

/* Catalogue et stock de démonstration (tableau temporaire, copié par creerBarman) */
static T_Produit** initialiserCatalogue(int* nb, T_Stock** stock)
{
    const char* noms[] = {"Biere", "Cola", "Cafe", "Vin"};
    int temps[] = {2, 1, 3, 2};
    *nb = 4;
    T_Produit** cat = malloc(*nb * sizeof(T_Produit*));
    *stock = NULL;

    for (int i = 0; i < *nb; i++)
    {
        T_Ingredient* ing = creerIngredient(i, (char*)noms[i]);
        T_LigneRecette* ligne = CreerLigne(ing, 1);
        cat[i] = creerProduit(i, (char*)noms[i], temps[i], ligne, 1);
        free(ligne);   /* creerProduit a copié la ligne */

        T_Ingredient* ingStock = creerIngredient(i, (char*)noms[i]);
        *stock = AjouterAuStock(*stock, CreerLigne(ingStock, 50));
    }
    return cat;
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
    int nb = 0;
    T_Produit** catalogue = initialiserCatalogue(&nb, &stock);
    p->barman = creerBarman(stock, catalogue, nb);
    free(catalogue);   /* le barman a copié le tableau de pointeurs */
    if (p->barman == NULL)
    {
        fprintf(stderr, "Erreur creation barman\n");
        return NULL;
    }
    recruterServeurs(p->barman, NB_SERVEURS);

    logPub(p, "Pub cree : %d tables de %d places, %d serveurs",
           NB_TABLES, CAPACITE_TABLE, NB_SERVEURS);