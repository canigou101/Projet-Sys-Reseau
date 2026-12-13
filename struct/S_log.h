#ifndef S_LOG_H
#define S_LOG_H

#include <stdio.h>
#include <stdarg.h>
#include <pthread.h>

typedef struct S_Log
{
    FILE* fichier;
    pthread_mutex_t mutex;      
} T_Log;


T_Log* logOuvrir(const char* nomFichier);


void logEcrire(T_Log* l, const char* fmt, ...);


void logFermer(T_Log* l);

#endif