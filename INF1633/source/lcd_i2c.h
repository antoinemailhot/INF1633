/*
 * Projet : INF1633
 * Module : lcd_i2c
 * Description : Pilote de l'ecran LCD 16x2 (HD44780) avec module I2C PCF8574.
 *               Branche sur le bus I2C1 : SDA = D14, SCL = D15.
 */

#ifndef LCD_I2C_H
#define LCD_I2C_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Adresse I2C du module : 0x27 (PCF8574) ou 0x3F (PCF8574A). */
#define LCD_ADDR  0x27U

/* Nombre de caracteres par ligne de l'ecran. */
#define LCD_LINE_LENGTH  16U

/*
 * @brief Initialise l'ecran en mode 4 bits, 2 lignes, curseur cache.
 * @return true si le module I2C repond.
 */
bool LCD_Init(void);

/* Efface l'ecran et replace le curseur en haut a gauche. */
void LCD_Clear(void);

/* Place le curseur a la colonne 'col' (0-15) de la ligne 'row' (0-1). */
void LCD_SetCursor(uint8_t col, uint8_t row);

/* Affiche une chaine de caracteres a la position du curseur. */
void LCD_Print(const char *text);

#ifdef __cplusplus
}
#endif

#endif /* LCD_I2C_H */
