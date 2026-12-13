#ifndef S_RESEAU_H
#define S_RESEAU_H

#include <pthread.h>
#include "C_Config.h"
#include "S_Message.h"


int reseauEnvoyerLigne(int socket, pthread_mutex_t* mutex, const char* fmt, ...);


int reseauRecevoirLigne(int socket, char* buf, int taille);

T_Message parserMessage(const char* ligne);


#define envoyerLigne(cn, ...) \
    reseauEnvoyerLigne((cn)->socket, &(cn)->mutexSocket, __VA_ARGS__)
#define recevoirLigne(cn, buf, taille) \
    reseauRecevoirLigne((cn)->socket, (buf), (taille))

#endif