#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 4242

int main()
{
    int socket_client;

    struct sockaddr_in adresse_serveur;

    socket_client = socket(AF_INET, SOCK_STREAM, 0);

    if (socket_client < 0)
    {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    adresse_serveur.sin_family = AF_INET;
    adresse_serveur.sin_port = htons(PORT);

    inet_pton(
        AF_INET,
        "127.0.0.1",
        &adresse_serveur.sin_addr);

    if (connect(
            socket_client,
            (struct sockaddr *)&adresse_serveur,
            sizeof(adresse_serveur)) < 0)
    {
        perror("connect");
        exit(EXIT_FAILURE);
    }

    printf("Connecte au serveur.\n");

    close(socket_client);

    return 0;
}