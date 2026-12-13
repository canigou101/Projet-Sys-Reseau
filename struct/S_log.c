#include <stdlib.h>
#include <time.h>
#include "S_Log.h"

T_Log* logOuvrir(const char* nomFichier)
{
    if (nomFichier == NULL) return NULL;

    T_Log* l = malloc(sizeof(T_Log));
    if (l == NULL)
    {
        fprintf(stderr, "Erreur allocation log\n");
        return NULL;
    }

    l->fichier = fopen(nomFichier, "a");
    if (l->fichier == NULL)
    {
        perror("fopen log");
        free(l);
        return NULL;
    }

    pthread_mutex_init(&l->mutex, NULL);
    return l;
}

void logEcrire(T_Log* l, const char* fmt, ...)
{
    if (l == NULL || l->fichier == NULL) return;

    char horodatage[32];
    time_t t = time(NULL);
    struct tm tmv;
    localtime_r(&t, &tmv);
    strftime(horodatage, sizeof(horodatage), "%Y-%m-%d %H:%M:%S", &tmv);

    pthread_mutex_lock(&l->mutex);
    fprintf(l->fichier, "[%s] ", horodatage);
    va_list args;
    va_start(args, fmt);
    vfprintf(l->fichier, fmt, args);
    va_end(args);
    fprintf(l->fichier, "\n");
    fflush(l->fichier);
    pthread_mutex_unlock(&l->mutex);
}

void logFermer(T_Log* l)
{
    if (l == NULL) return;
    if (l->fichier != NULL) fclose(l->fichier);
    pthread_mutex_destroy(&l->mutex);
    free(l);
}