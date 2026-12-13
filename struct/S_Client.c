#include "S_Client.h"
#include "S_Pub.h"
#include "S_Serveur.h"
#include <cstdlib>

int incrId=0;

T_Client* creerClient(char* nom)
{
    T_Client* res = malloc(sizeof(T_Client));
    if(res == NULL)
    {
        fprintf(stderr, "Erreur allocation client\n");
        exit(EXIT_FAILURE);
    }
    if(nom == NULL)
    {
        fprintf(stderr, "Nom invalide\n");
        free(res);
        exit(EXIT_FAILURE);
    }
    incrId++;
    res->id = incrId;
    res->nom = malloc(strlen(nom) + 1);
    if(res->nom == NULL)
    {
        fprintf(stderr, "Erreur allocation nom\n");
        free(res);
        exit(EXIT_FAILURE);
    }
    strcpy(res->nom, nom);
    return res;
}

void afficherClient(T_Client* c){
    printf("client %d \n c'est %s \n",c->id,c->nom);
}

void detruireClient(T_Client* c)
{
    if(c == NULL)
    {
        return;
    }

    free(c->nom);
    free(c);
}

int appelerServeur(T_Client* c, T_Serveur* s) 
{
    int reussite_appel = recevoir_appel(s, c);
    
    if (reussite_appel == -1) 
    {
        fprintf(stderr, "Serveur inexistant, appel annulé");
        return 1;
    }

    if (reussite_appel == 0) {
        fprintf(stderr, "Serveur indisponible actuellement, veuillez re-tenter ultérieurement...");
        return 1;
    }

    return 0;
}

