#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#include "../struct/S_Pub.h"
#include "../struct/S_Barman.h"
#include "../struct/S_Serveur.h"
#include "../struct/S_Comptoir.h"
#include "../struct/S_Stock.h"
#include "../struct/S_Produit.h"
#include "../struct/S_Ingredient.h"
#include "../struct/S_LigneRecette.h"
#include "../struct/C_Config.h"


int main(void)
{
    

    T_Pub* p = creerPub();

    if (p == NULL)
    {
        fprintf(stderr, "Impossible de demarrer le pub\n");
        return 1;
    }

  

    T_Comptoir* comptoir = creerComptoir();

    if (comptoir == NULL)
    {
        fprintf(stderr, "Erreur creation comptoir\n");
        return 1;
    }

    

    T_Ingredient* ingredients[4];

    ingredients[0] = creerIngredient(0, "Biere");
    ingredients[1] = creerIngredient(1, "Cola");
    ingredients[2] = creerIngredient(2, "Cafe");
    ingredients[3] = creerIngredient(3, "Vin");

    for (int i = 0; i < 4; i++)
    {
        if (ingredients[i] == NULL)
        {
            fprintf(stderr, "Erreur creation ingredient\n");
            return 1;
        }
    }

    

    T_Stock* stock = NULL;

    for (int i = 0; i < 4; i++)
    {
        T_LigneRecette* ligne =
            CreerLigne(ingredients[i], 20);

        stock = AjouterAuStock(stock, ligne);
    }

    

    T_Produit* catalogue[4];

    const char* noms[4] = {
        "Biere",
        "Cola",
        "Cafe",
        "Vin"
    };

    int temps[4] = {2, 1, 3, 2};

    for (int i = 0; i < 4; i++)
    {
        T_LigneRecette recette;

        recette.Ingredient = ingredients[i];
        recette.quantite = 1;

        catalogue[i] = creerProduit(
            i,
            (char*)noms[i],
            temps[i],
            &recette,
            1
        );

        if (catalogue[i] == NULL)
        {
            fprintf(stderr, "Erreur creation produit\n");
            return 1;
        }
    }

    

    T_Barman* barman = creerBarman(
        stock,
        catalogue,
        4
    );

    if (barman == NULL)
    {
        fprintf(stderr, "Erreur creation barman\n");
        return 1;
    }

    barman->comptoir = comptoir;

   

    if (recruterServeurs(barman, NB_SERVEURS) != 0)
    {
        fprintf(stderr, "Erreur recrutement serveurs\n");
        return 1;
    }

    T_Serveur* serveurs[NB_SERVEURS];

   

    for (int i = 0; i < NB_SERVEURS; i++)
    {
        serveurs[i] = creer_serveur(
            i,
            comptoir,
            p
        );

        if (serveurs[i] == NULL)
        {
            fprintf(stderr, "Erreur creation serveur %d\n", i);
            return 1;
        }

        barman->serveurs[i] = serveurs[i];
    }

 

    connecterServeurs(serveurs, NB_SERVEURS);

    p->surAppel = fonctionAppelServeur;
    p->surCommande = fonctionCommandeServeur;

    

    for (int i = 0; i < NB_SERVEURS; i++)
    {
        if (pthread_create(
                &serveurs[i]->thread,
                NULL,
                threadServeur,
                serveurs[i]) != 0)
        {
            fprintf(stderr, "Erreur thread serveur %d\n", i);
            return 1;
        }
    }

    

    demarrerBarman(barman);

    printf("================================\n");
    printf("       PUB DEMARRE\n");
    printf("================================\n");
    printf("Port : %d\n", PORT_PUB);
    printf("Tables : %d\n", NB_TABLES);
    printf("Serveurs : %d\n", NB_SERVEURS);
    printf("Barman : actif\n");
    printf("Boissons : 4\n");
    printf("================================\n");

   

    boucleAccept(p);

    return 0;
}