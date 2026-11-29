/*
 * Projet : INF1633
 * Module : horodatage
 * Description : Ajoute la date et l'heure au debut de chaque message du terminal.
 */

#include "horodatage.h"
#include "system_time.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "fsl_debug_console.h"

/* Taille maximale d'un message (sans l'horodatage). */
#define LOG_BUFFER_SIZE  128U

/*
 * Convertit la date et l'heure de compilation en secondes.
 * __DATE__ a la forme "Nov 28 2026" et __TIME__ la forme "18:41:00".
 */
static time_t Horodatage_GetCompileTime(void)
{
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    const char *date = __DATE__;
    const char *heure = __TIME__;
    char monthName[4];
    struct tm tm;
    int day, year, hour, minute, second;

    (void)sscanf(date, "%3s %d %d", monthName, &day, &year);
    (void)sscanf(heure, "%d:%d:%d", &hour, &minute, &second);

    memset(&tm, 0, sizeof(tm));
    tm.tm_year = year - 1900;                                     /* annees depuis 1900 */
    tm.tm_mon  = (int)((strstr(months, monthName) - months) / 3); /* 0 = janvier */
    tm.tm_mday = day;
    tm.tm_hour = hour;
    tm.tm_min  = minute;
    tm.tm_sec  = second;

    return mktime(&tm);
}

void Log_Printf(const char *format, ...)
{
    static time_t startTime = 0;
    char message[LOG_BUFFER_SIZE];
    struct tm *now;
    time_t currentTime;
    va_list args;

    /* L'heure de compilation est calculee une seule fois. */
    if (startTime == 0)
    {
        startTime = Horodatage_GetCompileTime();
    }

    /* Heure actuelle = heure de compilation + secondes depuis le demarrage. */
    currentTime = startTime + (time_t)SystemTime_GetSeconds();
    now = gmtime(&currentTime);

    /* Mettre en forme le message comme le ferait PRINTF. */
    va_start(args, format);
    (void)vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    PRINTF("[%04d-%02d-%02d %02d:%02d:%02d] %s",
           now->tm_year + 1900, now->tm_mon + 1, now->tm_mday,
           now->tm_hour, now->tm_min, now->tm_sec, message);
}
