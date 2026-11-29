/*
 * Projet : INF1633
 * Module : horodatage
 * Description : Ajoute la date et l'heure au debut de chaque message du terminal.
 *
 * La carte n'a pas de pile pour garder l'heure. L'heure de depart est donc
 * celle de la compilation (__DATE__ et __TIME__), a laquelle on ajoute les
 * secondes ecoulees depuis le demarrage (SystemTime_GetSeconds).
 * Pour avoir la bonne heure, il faut compiler et flasher juste avant l'utilisation.
 */

#ifndef HORODATAGE_H
#define HORODATAGE_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * @brief Affiche "[AAAA-MM-JJ HH:MM:SS] " suivi du message, comme PRINTF.
 */
void Log_Printf(const char *format, ...);

#ifdef __cplusplus
}
#endif

#endif /* HORODATAGE_H */
