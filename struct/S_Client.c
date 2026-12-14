#include "S_Client.h"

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

