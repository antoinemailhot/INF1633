/*
 * Projet : INF1633
 * Module : sensor_bmp280
 * Description : Lecture et compensation de la temperature et de la pression.
 *               Les formules de compensation proviennent de la fiche technique
 *               Bosch BMP280 (section 8.2).
 */

#include "sensor_bmp280.h"
#include "i2c_bus.h"

/* Registres du BMP280 */
#define BMP280_REG_CALIB      0x88U  /* 24 octets de calibration (0x88 a 0x9F) */
#define BMP280_REG_ID         0xD0U  /* Identifiant du capteur */
#define BMP280_REG_CTRL_MEAS  0xF4U  /* Surechantillonnage et mode */
#define BMP280_REG_CONFIG     0xF5U  /* Periode de mesure et filtre */
#define BMP280_REG_DATA       0xF7U  /* 6 octets : pression puis temperature */

#define BMP280_CHIP_ID        0x58U

/* Coefficients de calibration propres a chaque capteur (lus au demarrage). */
static uint16_t dig_T1;
static int16_t  dig_T2, dig_T3;
static uint16_t dig_P1;
static int16_t  dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9;

/* Valeur intermediaire calculee avec la temperature, utilisee pour la pression. */
static int32_t t_fine;

bool BMP280_Init(void)
{
    uint8_t id = 0U;
    uint8_t c[24];
    uint8_t value;

    /* 1. Verifier que le capteur repond et qu'il s'agit bien d'un BMP280. */
    if (!I2C_Bus_ReadReg(BMP280_ADDR, BMP280_REG_ID, &id, 1U) || (id != BMP280_CHIP_ID))
    {
        return false;
    }

    /* 2. Lire la calibration (format little-endian : octet bas en premier). */
    if (!I2C_Bus_ReadReg(BMP280_ADDR, BMP280_REG_CALIB, c, 24U))
    {
        return false;
    }

    dig_T1 = (uint16_t)(c[1] << 8 | c[0]);
    dig_T2 = (int16_t)(c[3] << 8 | c[2]);
    dig_T3 = (int16_t)(c[5] << 8 | c[4]);
    dig_P1 = (uint16_t)(c[7] << 8 | c[6]);
    dig_P2 = (int16_t)(c[9] << 8 | c[8]);
    dig_P3 = (int16_t)(c[11] << 8 | c[10]);
    dig_P4 = (int16_t)(c[13] << 8 | c[12]);
    dig_P5 = (int16_t)(c[15] << 8 | c[14]);
    dig_P6 = (int16_t)(c[17] << 8 | c[16]);
    dig_P7 = (int16_t)(c[19] << 8 | c[18]);
    dig_P8 = (int16_t)(c[21] << 8 | c[20]);
    dig_P9 = (int16_t)(c[23] << 8 | c[22]);

    /* 3. Config : mesure toutes les 1000 ms, filtre x4. */
    value = 0xA8U;
    if (!I2C_Bus_WriteReg(BMP280_ADDR, BMP280_REG_CONFIG, &value, 1U))
    {
        return false;
    }

    /* 4. Mode normal (mesures en continu), temperature x2, pression x16. */
    value = 0x57U;
    return I2C_Bus_WriteReg(BMP280_ADDR, BMP280_REG_CTRL_MEAS, &value, 1U);
}

/* Compensation de la temperature (fiche technique) : resultat en centiemes de C. */
static int32_t BMP280_CompensateTemperature(int32_t adc_T)
{
    int32_t var1, var2;

    var1 = ((((adc_T >> 3) - ((int32_t)dig_T1 << 1))) * ((int32_t)dig_T2)) >> 11;
    var2 = (((((adc_T >> 4) - ((int32_t)dig_T1)) * ((adc_T >> 4) - ((int32_t)dig_T1))) >> 12) *
            ((int32_t)dig_T3)) >> 14;
    t_fine = var1 + var2;

    return (t_fine * 5 + 128) >> 8;
}

/* Compensation de la pression (fiche technique, version 64 bits) : resultat en Pa. */
static uint32_t BMP280_CompensatePressure(int32_t adc_P)
{
    int64_t var1, var2, p;

    var1 = ((int64_t)t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)dig_P6;
    var2 = var2 + ((var1 * (int64_t)dig_P5) << 17);
    var2 = var2 + (((int64_t)dig_P4) << 35);
    var1 = ((var1 * var1 * (int64_t)dig_P3) >> 8) + ((var1 * (int64_t)dig_P2) << 12);
    var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)dig_P1) >> 33;

    if (var1 == 0)
    {
        return 0U; /* Evite une division par zero */
    }

    p = 1048576 - adc_P;
    p = (((p << 31) - var2) * 3125) / var1;
    var1 = (((int64_t)dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)dig_P8) * p) >> 19;
    p = ((p + var1 + var2) >> 8) + (((int64_t)dig_P7) << 4);

    return (uint32_t)(p / 256); /* Le resultat est en Pa x 256 */
}

bool BMP280_Read(int32_t *temperature, uint32_t *pressure)
{
    uint8_t d[6];
    int32_t adc_P, adc_T;

    /* Lire pression (3 octets) et temperature (3 octets) en une seule fois. */
    if (!I2C_Bus_ReadReg(BMP280_ADDR, BMP280_REG_DATA, d, 6U))
    {
        return false;
    }

    /* Valeurs brutes sur 20 bits. */
    adc_P = (int32_t)(((uint32_t)d[0] << 12) | ((uint32_t)d[1] << 4) | (d[2] >> 4));
    adc_T = (int32_t)(((uint32_t)d[3] << 12) | ((uint32_t)d[4] << 4) | (d[5] >> 4));

    /* La temperature doit etre calculee en premier (elle calcule t_fine). */
    *temperature = BMP280_CompensateTemperature(adc_T);
    *pressure    = BMP280_CompensatePressure(adc_P);

    return true;
}
