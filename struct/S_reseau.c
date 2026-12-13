#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include "S_Reseau.h"

int reseauEnvoyerLigne(int socket, pthread_mutex_t* mutex, const char* fmt, ...)
{
    char buf[TAILLE_LIGNE + 2];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(buf, TAILLE_LIGNE, fmt, args);
    va_end(args);
    if (n < 0) return -1;
    if (n > TAILLE_LIGNE - 1) n = TAILLE_LIGNE - 1;
    buf[n++] = '\n';

    if (mutex != NULL) pthread_mutex_lock(mutex);

    int envoye = 0;
    int res = 0;
    while (envoye < n)
    {
        ssize_t r = send(socket, buf + envoye, n - envoye, MSG_NOSIGNAL);
        if (r <= 0)
        {
            res = -1;
            break;
        }
        envoye += (int)r;
    }

    if (mutex != NULL) pthread_mutex_unlock(mutex);
    return res;
}

int reseauRecevoirLigne(int socket, char* buf, int taille)
{
    int i = 0;
    while (i < taille - 1)
    {
        char c;
        ssize_t r = recv(socket, &c, 1, 0);
        if (r <= 0) return -1;          /* déconnexion ou erreur */
        if (c == '\n') break;
        if (c != '\r') buf[i++] = c;
    }
    buf[i] = '\0';
    return i;
}

T_Message parserMessage(const char* ligne)
{
    T_Message m;
    m.commande = CMD_INCONNUE;
    m.argEntier = 0;
    m.argTexte[0] = '\0';

    if      (strcmp(ligne, "TABLES") == 0)   m.commande = CMD_TABLES;
    else if (strcmp(ligne, "MENU") == 0)     m.commande = CMD_MENU;
    else if (strcmp(ligne, "LEAVE") == 0)    m.commande = CMD_LEAVE;
    else if (strcmp(ligne, "CALL") == 0)     m.commande = CMD_CALL;
    else if (strcmp(ligne, "QUIT") == 0)     m.commande = CMD_QUIT;
    else if (strcmp(ligne, "READY") == 0)    { m.commande = CMD_READY; m.argEntier = 1; }
    else if (strcmp(ligne, "NOTREADY") == 0) { m.commande = CMD_READY; m.argEntier = 0; }
    else if (strcmp(ligne, "VOTE YES") == 0) { m.commande = CMD_VOTE;  m.argEntier = 1; }
    else if (strcmp(ligne, "VOTE NO") == 0)  { m.commande = CMD_VOTE;  m.argEntier = 0; }
    else if (sscanf(ligne, "JOIN %d", &m.argEntier) == 1)  m.commande = CMD_JOIN;
    else if (sscanf(ligne, "ORDER %d", &m.argEntier) == 1) m.commande = CMD_ORDER;
    else if (strncmp(ligne, "SAY ", 4) == 0)
    {
        m.commande = CMD_SAY;
        strncpy(m.argTexte, ligne + 4, TAILLE_LIGNE - 1);
        m.argTexte[TAILLE_LIGNE - 1] = '\0';
    }
    else if (strncmp(ligne, "HELLO ", 6) == 0)
    {
        m.commande = CMD_HELLO;
        strncpy(m.argTexte, ligne + 6, TAILLE_LIGNE - 1);
        m.argTexte[TAILLE_LIGNE - 1] = '\0';
    }
    return m;
}