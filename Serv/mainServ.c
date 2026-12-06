
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>




#define PORT 4242

int main()
{
    int socket_serveur;
    int socket_client;

    struct sockaddr_in adresse_serveur;
    struct sockaddr_in adresse_client;

    socklen_t taille_client = sizeof(adresse_client);

    socket_serveur = socket(AF_INET, SOCK_STREAM, 0);

    if (socket_serveur < 0)
    {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    adresse_serveur.sin_family = AF_INET;
    adresse_serveur.sin_addr.s_addr = INADDR_ANY;
    adresse_serveur.sin_port = htons(PORT);

    if (bind(socket_serveur,
             (struct sockaddr *)&adresse_serveur,
             sizeof(adresse_serveur)) < 0)
    {
        perror("bind");
        exit(EXIT_FAILURE);
    }

    if (listen(socket_serveur, 5) < 0)
    {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    printf("Serveur en attente sur le port %d...\n", PORT);

    while (1)
    {
        socket_client = accept(
            socket_serveur,
            (struct sockaddr *)&adresse_client,
            &taille_client);

        if (socket_client < 0)
        {
            perror("accept");
            continue;
        }

        printf("Un client est connecte.\n");

        close(socket_client);
    }

    close(socket_serveur);

    return 0;
}