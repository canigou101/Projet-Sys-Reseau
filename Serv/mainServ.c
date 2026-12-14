#include "../struct/S_Pub.h"

int main(void)
{
    T_Pub* p = creerPub();
    if (p == NULL)
    {
        fprintf(stderr, "Impossible de demarrer le pub\n");
        return 1;
    }

   

    boucleAccept(p);
    return 0;
}