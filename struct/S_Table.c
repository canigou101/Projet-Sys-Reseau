#include "S_Table.h"

int idIncrT = 0;


/* Creation d'une table */

T_Table* creerTable(int capacite)
{
    T_Table* res = malloc(sizeof(T_Table));

    if (res == NULL)
    {
        fprintf(stderr, "Erreur creation table %d\n", idIncrT);
        exit(EXIT_FAILURE);
    }

    res->tabClient = malloc(capacite * sizeof(T_Client*));

    if (res->tabClient == NULL)
    {
        fprintf(stderr, "Erreur allocation places table\n");
        free(res);
        exit(EXIT_FAILURE);
    }

    idIncrT++;

    res->id = idIncrT;
    res->capacite = capacite;
    res->etat = TABLE_LIBRE;
    res->serveur = NULL;

    for (int i = 0; i < capacite; i++)
    {
        res->tabClient[i] = NULL;
    }

    return res;
}


/* Nombre de places restantes */

int placeRestantes(T_Table* c)
{
    if (c == NULL)
    {
        fprintf(stderr, "Table invalide\n");
        return -1;
    }

    int res = c->capacite;

    for (int i = 0; i < c->capacite; i++)
    {
        if (c->tabClient[i] != NULL)
        {
            res--;
        }
    }

    return res;
}


/* Ajouter un client */

int ajouterClient(T_Table* maTable, T_Client* monClient)
{
    if (maTable == NULL || monClient == NULL)
    {
        fprintf(stderr, "Parametres invalides ajouterClient\n");
        return 1;
    }

    if (placeRestantes(maTable) == 0)
    {
        fprintf(stderr, "Table %d pleine\n", maTable->id);
        return 1;
    }

    int i = 0;

    while (i < maTable->capacite &&
           maTable->tabClient[i] != NULL)
    {
        i++;
    }

    maTable->tabClient[i] = monClient;

    if (maTable->etat == TABLE_LIBRE)
    {
        maTable->etat = TABLE_OCCUPEE;
    }

    return 0;
}


/* Retirer un client */

void sortirClient(T_Table* maTable, T_Client* monClient)
{
    if (maTable == NULL || monClient == NULL)
    {
        return;
    }

    for (int i = 0; i < maTable->capacite; i++)
    {
        if (maTable->tabClient[i] == monClient)
        {
            maTable->tabClient[i] = NULL;

            if (placeRestantes(maTable) == maTable->capacite)
            {
                maTable->etat = TABLE_LIBRE;
            }

            return;
        }
    }
}


/* Destruction d'une table */

void detruireTable(T_Table* t)
{
    if (t == NULL)
    {
        return;
    }

    free(t->tabClient);
    free(t);
}


/* Changer l'etat d'une table */

void changerEtat(T_Table* t, T_EtatTable nouvelEtat)
{
    if (t == NULL)
    {
        fprintf(stderr, "Table invalide dans changerEtat\n");
        return;
    }

    t->etat = nouvelEtat;
}


/* Nom de l'etat */

const char* nomEtat(T_EtatTable e)
{
    switch (e)
    {
        case TABLE_LIBRE:
            return "LIBRE";

        case TABLE_OCCUPEE:
            return "OCCUPEE";

        case TABLE_ATTENTE_SERVEUR:
            return "ATTENTE_SERVEUR";

        case TABLE_PRISE_COMMANDE:
            return "PRISE_COMMANDE";

        case TABLE_COMMANDE_EN_COURS:
            return "COMMANDE_EN_COURS";

        case TABLE_LIVRAISON:
            return "LIVRAISON";
    }

    return "INCONNU";
}


/* Deplacement d'un serveur vers une table */

int deplacement(T_Table* t, T_Serveur* s)
{
    if (t == NULL || s == NULL)
    {
        fprintf(stderr, "Table ou serveur invalide\n");
        return 1;
    }

    if (t->serveur == NULL)
    {
        sleep(3);

        t->serveur = s;

        return 0;
    }

    fprintf(stderr, "Il y a deja un serveur a cette table\n");

    return 1;
}