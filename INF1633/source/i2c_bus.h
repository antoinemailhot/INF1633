/*
 * Projet : INF1633
 * Module : i2c_bus
 * Description : Bus I2C1 partage par le BMP280 et l'ecran LCD.
 *               PTD6 = SDA (D14), PTD7 = SCL (D15).
 */

#ifndef I2C_BUS_H
#define I2C_BUS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Initialise les broches et le bus I2C1 a 100 kHz. */
void I2C_Bus_Init(void);

/* Ecrit 'length' octets dans le registre 'reg' de l'esclave 'address'. */
bool I2C_Bus_WriteReg(uint8_t address, uint8_t reg, uint8_t *data, uint32_t length);

/* Lit 'length' octets a partir du registre 'reg' de l'esclave 'address'. */
bool I2C_Bus_ReadReg(uint8_t address, uint8_t reg, uint8_t *data, uint32_t length);

/* Ecrit des octets sans numero de registre (utilise par le LCD / PCF8574). */
bool I2C_Bus_Write(uint8_t address, uint8_t *data, uint32_t length);

#ifdef __cplusplus
}
#endif

#endif /* I2C_BUS_H */
