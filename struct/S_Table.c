#include "S_Table.h"

int idIncrT=0;

T_Table* creerTable(int capacite){
    T_Table* res = malloc(sizeof(T_Table));

    if (res== NULL){
        fprintf(stderr, "erreur dans la création de la table %d", idIncrT);
        exit(EXIT_FAILURE);
    }

    res->tabClient = malloc(capacite * sizeof(T_Client*));
    if (res->tabClient == NULL){
        fprintf(stderr, "erreur dans la création des places de la table %d", idIncrT);
        exit(EXIT_FAILURE);
    }
    
    idIncrT++;
    res->id=idIncrT;
    res->capacite=capacite;
    res->etat = TABLE_LIBRE;
    res->serveur = NULL;
    

    for (int i = 0; i < capacite; i++)
    {
        res->tabClient[i]= NULL;
    }
    

    return res;
}


int placeRestantes(T_Table* c){
    if (c==NULL)
    {
        fprintf(stderr, "mauvais parametre table, dans placeRestante");
        return -1;
    }
    
    int res= c->capacite;
    for (int i=0 ; i<c->capacite; i++){
        if (c->tabClient[i]!= NULL ){
            res--;
        }
    }
    return res;
}

int ajouterClient(T_Table *maTable, T_Client *monClient){
    if(maTable==NULL){
        fprintf(stderr,"mauvais parametres de table de la fonction ajouterClient");
        return 1;
    }
    if(monClient==NULL){
        fprintf(stderr,"mauvais parametres de client de la fonction ajouterClient");
        return 1;
    }
    if (placeRestantes(maTable)==0 ){
        fprintf(stderr,"plus de place dans la table %d",maTable->id);
        return 1;
    }
    int i =0;
    while (i < maTable->capacite && (maTable->tabClient[i]!=NULL) )
    {
        i++;
    }
    maTable->tabClient[i]=monClient;
    if (maTable->etat == TABLE_LIBRE)
    {
        maTable->etat = TABLE_OCCUPEE;
    }
    return 0;
}

void sortirClient(T_Table* maTable, T_Client* monClient){
    if (maTable==NULL)
    {
        fprintf(stderr,"mauvais arguments table dans la fonction sortirClient");
        return;
    }
    if (monClient==NULL)
    {
        fprintf(stderr,"mauvais arguments client dans la fonction sortirClient");
        return;
    }
    for(int i =0 ; i<maTable->capacite; i++){
        if ((maTable->tabClient[i])->id == monClient->id)
        {
            detruireClient(monClient);
            maTable->tabClient[i]=NULL;
            if (placeRestantes(maTable) == maTable->capacite)
            {
                maTable->etat = TABLE_LIBRE;
            }
        }
    }
}

void detruireTable(T_Table *t){
    if (t==NULL)
    {
        return;
    }
    for (int i =0 ; i<t->capacite ; i++){
        sortirClient(t,t->tabClient[i]);
    }
    free(t->tabClient);
    free(t);
}

void changerEtat(T_Table* t, T_EtatTable nouvelEtat){
    if (t==NULL)
    {
        fprintf(stderr,"mauvais parametre table dans changerEtat");
        return;
    }
    t->etat = nouvelEtat;
}

const char* nomEtat(T_EtatTable e){
    switch (e)
    {
        case TABLE_LIBRE:             return "LIBRE";
        case TABLE_OCCUPEE:           return "OCCUPEE";
        case TABLE_ATTENTE_SERVEUR:   return "ATTENTE_SERVEUR";
        case TABLE_PRISE_COMMANDE:    return "PRISE_COMMANDE";
        case TABLE_COMMANDE_EN_COURS: return "COMMANDE_EN_COURS";
        case TABLE_LIVRAISON:         return "LIVRAISON";
    }
    return "INCONNU";
}

int appelerServeur(T_Serveur* s) 
{
    int reussite_appel = recevoir_appel(s);
    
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

int deplacement(T_Table* t, T_Serveur* s) 
{
    if (t->serveur == NULL) {
        sleep(3);
        t->serveur = s;
        return 0;
    } 
    
    fprintf(stderr, "Il y a déjà un serveur à cette table.");
    return 1;
}