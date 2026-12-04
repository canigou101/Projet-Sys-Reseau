#include "S_Table.h"

int idIncrT=0;

T_Table* creerTable(){
    T_Table* res = malloc(sizeof(T_Table));

    if (res== NULL){
        fprintf(stderr, "erreur dans la création de la table %d", idIncrT);
        exit(EXIT_FAILURE);
    }
    
    idIncrT++;
    res->id=idIncrT;
    

    for (int i = 0; i < TailleTable; i++)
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
    
    int res= TailleTable;
    for (int i=0 ; i<TailleTable; i++){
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
    while (i < TailleTable && (maTable->tabClient[i]!=NULL) )
    {
        i++;
    }
    maTable->tabClient[i]=monClient;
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
    for(int i =0 ; i<TailleTable; i++){
        if ((maTable->tabClient[i])->id == monClient->id)
        {
            detruireClient(monClient);
            maTable->tabClient[i]=NULL;
        }
    }
}

void detruireTable(T_Table *t){
    if (t==NULL)
    {
        return;
    }
    for (int i =0 ; i<TailleTable ; i++){
        sortirClient(t,t->tabClient[i]);
    }
    free(t);
}