/*
 * Projet : INF1633
 * Module : sensor_bmp280
 * Description : Pilote du capteur BMP280 (module HW-611) sur le bus I2C1.
 *               Alimentation 3.3 V seulement.
 */

#ifndef SENSOR_BMP280_H
#define SENSOR_BMP280_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Adresse I2C : 0x76 si SDO est relie a GND, 0x77 si SDO est relie a VCC. */
#define BMP280_ADDR  0x76U

/*
 * @brief Verifie l'identifiant du capteur, lit sa calibration d'usine
 *        et demarre les mesures en continu.
 * @return true si le capteur repond correctement.
 */
bool BMP280_Init(void);

/*
 * @brief Lit la temperature et la pression.
 * @param temperature Temperature en centiemes de degre C (2245 = 22.45 C).
 * @param pressure    Pression en Pa (101325 = 1013.25 hPa).
 * @return true si la lecture a reussi.
 */
bool BMP280_Read(int32_t *temperature, uint32_t *pressure);

#ifdef __cplusplus
}
#endif

#endif /* SENSOR_BMP280_H */
