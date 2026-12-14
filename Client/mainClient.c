#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "../struct/C_Config.h"
#include "../struct/S_Reseau.h"
#include "../struct/S_Log.h"

static T_Log* logc;

static void* threadLecture(void* arg)
{
    int s = *(int*)arg;
    char buf[TAILLE_LIGNE];

    while (reseauRecevoirLigne(s, buf, sizeof(buf)) >= 0)
    {
        printf("< %s\n", buf);
        fflush(stdout);
        logEcrire(logc, "< %s", buf);
    }
    printf("Connexion fermee par le pub.\n");
    logEcrire(logc, "Connexion fermee par le pub");
    exit(0);
    return NULL;
}

int main(int argc, char** argv)
{
    const char* ip = (argc > 1) ? argv[1] : "127.0.0.1";
    logc = logOuvrir("client.log");

    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) { perror("socket"); return 1; }

    struct sockaddr_in adr;
    memset(&adr, 0, sizeof(adr));
    adr.sin_family = AF_INET;
    adr.sin_port = htons(PORT_PUB);
    if (inet_pton(AF_INET, ip, &adr.sin_addr) != 1)
    {
        fprintf(stderr, "Adresse IP invalide : %s\n", ip);
        return 1;
    }

    if (connect(s, (struct sockaddr*)&adr, sizeof(adr)) < 0)
    {
        perror("connect");
        return 1;
    }
    logEcrire(logc, "Connecte a %s:%d", ip, PORT_PUB);

    pthread_t th;
    pthread_create(&th, NULL, threadLecture, &s);

    char ligne[TAILLE_LIGNE];
    while (fgets(ligne, sizeof(ligne), stdin) != NULL)
    {
        ligne[strcspn(ligne, "\r\n")] = '\0';
        if (ligne[0] == '\0') continue;
        logEcrire(logc, "> %s", ligne);
        if (reseauEnvoyerLigne(s, NULL, "%s", ligne) < 0) break;
    }

    close(s);
    logFermer(logc);
    return 0;
}