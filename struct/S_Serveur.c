#include "S_Serveur.h"
#include "S_Pub.h"
#include "S_Salle.h"
#include "S_Reseau.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

/* Liste des serveurs du pub */

static T_Serveur** listeServeurs = NULL;
static int nombreServeurs = 0;

static pthread_mutex_t mutexAffectation =
    PTHREAD_MUTEX_INITIALIZER;


/* Connecter les serveurs au pub */

void connecterServeurs(T_Serveur** serveurs, int nbServeurs)
{
    pthread_mutex_lock(&mutexAffectation);

    listeServeurs = serveurs;
    nombreServeurs = nbServeurs;

    pthread_mutex_unlock(&mutexAffectation);
}


/* Creation d'un serveur */

T_Serveur* creer_serveur(int id, T_Comptoir* comptoir, T_Pub* pub)
{
    if (id < 0 || id >= NB_SERVEURS ||
        comptoir == NULL || pub == NULL)
    {
        fprintf(stderr, "Parametres invalides serveur\n");
        return NULL;
    }

    T_Serveur* s = calloc(1, sizeof(T_Serveur));

    if (s == NULL)
        return NULL;

    s->id = id;
    s->comptoir = comptoir;
    s->pub = pub;

    s->commande = NULL;
    s->idTable = -1;
    s->etat = DISPONIBLE;

    if (pthread_mutex_init(&s->mutex, NULL) != 0)
    {
        free(s);
        return NULL;
    }

    if (pthread_cond_init(&s->cond, NULL) != 0)
    {
        pthread_mutex_destroy(&s->mutex);
        free(s);
        return NULL;
    }

    return s;
}


/* Destruction */

void detruire_serveur(T_Serveur* s)
{
    if (s == NULL)
        return;

    /* Le thread doit deja etre termine. */

    pthread_cond_destroy(&s->cond);
    pthread_mutex_destroy(&s->mutex);

    free(s);
}


/* Recevoir un appel */

int recevoirAppel(T_Serveur* s, int idTable)
{
    if (s == NULL || idTable < 0)
        return -1;

    pthread_mutex_lock(&s->mutex);

    if (s->etat != DISPONIBLE || s->idTable != -1)
    {
        pthread_mutex_unlock(&s->mutex);
        return 0;
    }

    s->idTable = idTable;
    s->etat = EN_PRISE_DE_COMMANDE;

    pthread_cond_signal(&s->cond);

    pthread_mutex_unlock(&s->mutex);

    return 1;
}


/* Enregistrer une commande */

int enregistrerCommande(T_Serveur* s, T_Commande* commande)
{
    if (s == NULL || commande == NULL)
        return -1;

    pthread_mutex_lock(&s->mutex);

    if (s->etat != EN_PRISE_DE_COMMANDE ||
        s->commande != NULL ||
        s->idTable != commande->idTable)
    {
        pthread_mutex_unlock(&s->mutex);
        return 0;
    }

    commande->idServeur = s->id;

    s->commande = commande;
    s->etat = EN_TRANSMISSION_DE_COMMANDE;

    pthread_cond_signal(&s->cond);

    pthread_mutex_unlock(&s->mutex);

    return 1;
}


/* Deposer une commande au comptoir */

void deposerCommande(T_Serveur* s)
{
    if (s == NULL || s->comptoir == NULL)
        return;

    pthread_mutex_lock(&s->mutex);

    T_Commande* commande = s->commande;

    if (commande == NULL ||
        s->etat != EN_TRANSMISSION_DE_COMMANDE)
    {
        pthread_mutex_unlock(&s->mutex);
        return;
    }

    int idCommande = commande->id;

    pthread_mutex_lock(&s->comptoir->mutex);

    commande->etat = COMMANDE_EN_ATTENTE;

    enfiler(
        &s->comptoir->commandesDeposees,
        commande
    );

    /* Reveiller le barman */

    pthread_cond_signal(
        &s->comptoir->condNouvelleCommande
    );

    pthread_mutex_unlock(&s->comptoir->mutex);

    s->commande = NULL;

    /*
     * Le serveur reste occupe jusqu'a la livraison.
     * Il attendra sa commande prete.
     */
    s->etat = EN_LIVRAISON_DE_COMANDE;

    pthread_mutex_unlock(&s->mutex);

    printf("Serveur %d : commande %d transmise au barman\n",
           s->id, idCommande);
}


/* Recuperer une commande prete */

void recupererCommandePrete(T_Serveur* s)
{
    if (s == NULL || s->comptoir == NULL)
        return;

    pthread_mutex_lock(&s->comptoir->mutex);

    T_Commande* commande = defiler(
        &s->comptoir->commandesPretes[s->id]
    );

    pthread_mutex_unlock(&s->comptoir->mutex);

    if (commande == NULL)
        return;

    pthread_mutex_lock(&s->mutex);

    s->commande = commande;
    s->etat = EN_LIVRAISON_DE_COMANDE;

    pthread_mutex_unlock(&s->mutex);

    printf("Serveur %d : commande %d recuperee\n",
           s->id, commande->id);
}


/* Livrer la commande */

void livrer_commandes(T_Serveur* s)
{
    if (s == NULL)
        return;

    pthread_mutex_lock(&s->mutex);

    T_Commande* commande = s->commande;

    pthread_mutex_unlock(&s->mutex);

    if (commande == NULL)
        return;

    int idTable = commande->idTable;
    int idCommande = commande->id;

    printf("Serveur %d : livraison commande %d table %d\n",
           s->id, idCommande, idTable);

    /* Simulation du deplacement */

    sleep(3);

    commande->etat = COMMANDE_LIVREE;

    /* Liberer la table et son serveur */

    pthread_mutex_lock(&s->pub->mutexTables);

    T_Table* table = trouverTable(s->pub, idTable);

    if (table != NULL && table->serveur == s)
    {
        table->serveur = NULL;

        changerEtat(table, TABLE_OCCUPEE);
    }

    pthread_mutex_unlock(&s->pub->mutexTables);

    /* Informer les clients */

    diffuserTable(
        s->pub,
        idTable,
        NULL,
        "DELIVERY %d",
        idCommande
    );

    printf("Serveur %d : commande %d livree\n",
           s->id, idCommande);

    detruireCommande(commande);

    pthread_mutex_lock(&s->mutex);

    s->commande = NULL;
    s->idTable = -1;
    s->etat = DISPONIBLE;

    pthread_cond_signal(&s->cond);

    pthread_mutex_unlock(&s->mutex);
}


/* Thread principal du serveur */

void* threadServeur(void* arg)
{
    T_Serveur* s = (T_Serveur*)arg;

    if (s == NULL || s->comptoir == NULL)
        return NULL;

    T_Comptoir* c = s->comptoir;

    while (1)
    {
        pthread_mutex_lock(&s->mutex);

        /* Attendre un appel */
        while (s->etat == DISPONIBLE)
        {
            pthread_cond_wait(&s->cond, &s->mutex);
        }

        if (s->etat == FIN_SERVICE)
        {
            pthread_mutex_unlock(&s->mutex);
            break;
        }

        enum etatServeur etat = s->etat;

        pthread_mutex_unlock(&s->mutex);

        switch (etat)
        {
            case EN_PRISE_DE_COMMANDE:
            {
                pthread_mutex_lock(&s->mutex);

                printf("Serveur %d : arrive a la table %d\n",
                       s->id, s->idTable);

                /* Attendre que le client commande */
                while (s->etat == EN_PRISE_DE_COMMANDE)
                {
                    pthread_cond_wait(
                        &s->cond,
                        &s->mutex
                    );
                }

                pthread_mutex_unlock(&s->mutex);
                break;
            }

            case EN_TRANSMISSION_DE_COMMANDE:
            {
                /* Transmettre la commande au barman */
                deposerCommande(s);
                break;
            }

            case EN_LIVRAISON_DE_COMANDE:
            {
                

                pthread_mutex_lock(&c->mutex);

                while (c->commandesPretes[s->id].tete == NULL)
                {
                    pthread_cond_wait(
                        &c->condCommandePrete,
                        &c->mutex
                    );
                }

                pthread_mutex_unlock(&c->mutex);

                
                recupererCommandePrete(s);

                pthread_mutex_lock(&s->mutex);

                int peutLivrer =
                    (s->etat == EN_LIVRAISON_DE_COMANDE &&
                     s->commande != NULL);

                pthread_mutex_unlock(&s->mutex);

                if (peutLivrer)
                {
                    
                    livrer_commandes(s);
                }

                break;
            }

            case FIN_SERVICE:
                break;

            default:
                break;
        }
    }

    printf("Serveur %d : fin du service\n", s->id);

    return NULL;
}


/* Arreter un serveur */

void terminerServiceServeur(T_Serveur* s)
{
    if (s == NULL)
        return;

    pthread_mutex_lock(&s->mutex);

    s->etat = FIN_SERVICE;

    pthread_cond_broadcast(&s->cond);

    pthread_mutex_unlock(&s->mutex);

    pthread_join(s->thread, NULL);
}


/* Fonction appelee par CMD_CALL */

void fonctionAppelServeur(T_Pub* p, T_Connexion* cn)
{
    if (p == NULL || cn == NULL)
        return;

    int idTable = cn->idTable;

    pthread_mutex_lock(&p->mutexTables);

    T_Table* table = trouverTable(p, idTable);

    if (table == NULL)
    {
        pthread_mutex_unlock(&p->mutexTables);
        envoyerLigne(cn, "ERR table inconnue");
        return;
    }

    pthread_mutex_lock(&mutexAffectation);

    if (table->serveur != NULL)
    {
        pthread_mutex_unlock(&mutexAffectation);
        pthread_mutex_unlock(&p->mutexTables);

        envoyerLigne(cn, "ERR serveur deja appele");
        return;
    }

    T_Serveur* disponible = NULL;

    for (int i = 0; i < nombreServeurs; i++)
    {
        T_Serveur* s = listeServeurs[i];

        if (s != NULL && recevoirAppel(s, idTable) == 1)
        {
            disponible = s;
            break;
        }
    }

    if (disponible != NULL)
    {
        table->serveur = disponible;
        changerEtat(table, TABLE_PRISE_COMMANDE);
    }

    pthread_mutex_unlock(&mutexAffectation);
    pthread_mutex_unlock(&p->mutexTables);

    if (disponible == NULL)
    {
        envoyerLigne(cn, "ERR aucun serveur disponible");
        return;
    }

    diffuserTable(
        p,
        idTable,
        NULL,
        "SERVER_COMING"
    );

    printf("Serveur %d appele a la table %d\n",
           disponible->id, idTable);
}


/* Fonction appelee par CMD_ORDER */

int fonctionCommandeServeur(
    T_Pub* p,
    T_Connexion* cn,
    int idProduit)
{
    if (p == NULL || cn == NULL || idProduit < 0)
        return 0;

    int idTable = cn->idTable;

    pthread_mutex_lock(&p->mutexTables);

    T_Table* table = trouverTable(p, idTable);

    if (table == NULL || table->serveur == NULL)
    {
        pthread_mutex_unlock(&p->mutexTables);
        return 0;
    }

    T_Serveur* serveur = table->serveur;

    int produits[1] = { idProduit };

    T_Commande* commande = creerCommande(
        idTable,
        serveur->id,
        produits,
        1
    );

    if (commande == NULL)
    {
        pthread_mutex_unlock(&p->mutexTables);
        return 0;
    }

    int idCommande = commande->id;
    int idServeur = serveur->id;

    int resultat = enregistrerCommande(
        serveur,
        commande
    );

    if (resultat != 1)
    {
        detruireCommande(commande);

        pthread_mutex_unlock(&p->mutexTables);
        return 0;
    }

    changerEtat(table, TABLE_COMMANDE_EN_COURS);

    pthread_mutex_unlock(&p->mutexTables);

    printf("Commande %d : produit %d, table %d, serveur %d\n",
           idCommande,
           idProduit,
           idTable,
           idServeur);

    return 1;
}