#ifndef S_SERVEUR_H
#define S_SERVEUR_H

#include <pthread.h>
#include "S_Client.h"
#include "S_Table.h"
#include "S_Comptoir.h"

enum etatServeur {
    DISPONIBLE,
    EN_PRISE_DE_COMMANDE,
    EN_TRANSMISSION_DE_COMMANDE,
    EN_LIVRAISON_DE_COMANDE,
    FIN_SERVICE
};

typedef struct S_Serveur {
    int id;
    T_Commande* commande;
    T_Comptoir* comptoir;
    pthread_t thread;
    enum etatServeur etat;
} T_Serveur;

T_Serveur* creer_serveur(pthread_t thread);
void detruire_serveur(T_Serveur* serveur);

/*Retourne -1 si le serveur n'existe pas, 0 si indisponible, et 1 si l'appel passe*/
int recevoir_appel(T_Serveur* s, T_Client* c, T_Table* t);
void deplacement(T_Table* table);
void clients_prets(T_Table* table);
void enregistrer_commandes(T_Table* table);
void quitter_table(T_Table* table);
void livrer_commandes();
void deposerCommande(T_Serveur* serveur);
void recupererCommandePrete(T_Serveur* serveur);



#endif