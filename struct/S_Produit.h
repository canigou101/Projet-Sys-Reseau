#ifndef S_PRODUIT_H
#define S_PRODUIT_H

typedef struct S_LigneRecette
{
    int idIngredient;  
    int quantite;      
} T_LigneRecette;

typedef struct S_Produit
{
    int id;
    char* nom;
    int tempsDePrep;            
    T_LigneRecette* recette;    
    int nbIngredients;
} T_Produit;

/* crée un produit  */
T_Produit* creerProduit(int id, char* nom, int tempsDePrep,
                        T_LigneRecette* recette, int nbIngredients);

/* affiche un produit et sa recette */
void afficherProduit(T_Produit* p);

/* libère un produit */
void detruireProduit(T_Produit* p);

#endif