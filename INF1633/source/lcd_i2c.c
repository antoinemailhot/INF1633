/*
 * Projet : INF1633
 * Module : lcd_i2c
 * Description : Commande de l'ecran HD44780 a travers l'expandeur PCF8574.
 *
 * Le PCF8574 recoit un octet par I2C et le place sur ses 8 sorties :
 *   P0 = RS (0 = commande, 1 = caractere)
 *   P1 = RW (toujours 0 : ecriture)
 *   P2 = EN (front descendant = l'ecran lit les donnees)
 *   P3 = retroeclairage
 *   P4 a P7 = D4 a D7 (l'ecran est utilise en mode 4 bits)
 * Chaque octet est donc envoye en deux moities (4 bits de poids fort, puis faible).
 */

#include "lcd_i2c.h"
#include "i2c_bus.h"

#include "fsl_common.h"

#define LCD_RS         0x01U
#define LCD_EN         0x04U
#define LCD_BACKLIGHT  0x08U

/* Commandes du HD44780 */
#define LCD_CMD_CLEAR       0x01U
#define LCD_CMD_ENTRY_MODE  0x06U  /* Curseur se deplace vers la droite */
#define LCD_CMD_DISPLAY_ON  0x0CU  /* Ecran allume, curseur cache */
#define LCD_CMD_4BIT_2LINE  0x28U  /* Mode 4 bits, 2 lignes, caracteres 5x8 */
#define LCD_CMD_SET_DDRAM   0x80U  /* Position du curseur */

static void LCD_DelayMs(uint32_t ms)
{
    SDK_DelayAtLeastUs(ms * 1000U, SystemCoreClock);
}

/* Envoie 4 bits (dans les bits 7-4 de 'nibble') avec une impulsion sur EN. */
static bool LCD_WriteNibble(uint8_t nibble, uint8_t mode)
{
    uint8_t data = (nibble & 0xF0U) | mode | LCD_BACKLIGHT;
    uint8_t buffer[2];

    buffer[0] = data | LCD_EN;  /* EN = 1 */
    buffer[1] = data;           /* EN = 0 : l'ecran lit D4-D7 */

    return I2C_Bus_Write(LCD_ADDR, buffer, 2U);
}

/* Envoie un octet complet : 4 bits de poids fort, puis 4 bits de poids faible. */
static void LCD_Send(uint8_t value, uint8_t mode)
{
    (void)LCD_WriteNibble(value & 0xF0U, mode);
    (void)LCD_WriteNibble((uint8_t)(value << 4), mode);
}

static void LCD_Command(uint8_t command)
{
    LCD_Send(command, 0U);
}

bool LCD_Init(void)
{
    /* Attendre que l'ecran soit alimente correctement. */
    LCD_DelayMs(50U);

    /* Sequence de demarrage de la fiche technique HD44780 (passage en mode 4 bits). */
    if (!LCD_WriteNibble(0x30U, 0U))
    {
        return false; /* Le module I2C ne repond pas */
    }
    LCD_DelayMs(5U);
    (void)LCD_WriteNibble(0x30U, 0U);
    LCD_DelayMs(1U);
    (void)LCD_WriteNibble(0x30U, 0U);
    LCD_DelayMs(1U);
    (void)LCD_WriteNibble(0x20U, 0U);  /* Mode 4 bits */
    LCD_DelayMs(1U);

    /* Configuration de l'ecran. */
    LCD_Command(LCD_CMD_4BIT_2LINE);
    LCD_Command(LCD_CMD_DISPLAY_ON);
    LCD_Command(LCD_CMD_ENTRY_MODE);
    LCD_Clear();

    return true;
}

void LCD_Clear(void)
{
    LCD_Command(LCD_CMD_CLEAR);
    LCD_DelayMs(2U); /* L'effacement prend environ 1.5 ms */
}

void LCD_SetCursor(uint8_t col, uint8_t row)
{
    /* La ligne 0 commence a l'adresse 0x00, la ligne 1 a l'adresse 0x40. */
    uint8_t address = (row == 0U) ? col : (uint8_t)(0x40U + col);

    LCD_Command(LCD_CMD_SET_DDRAM | address);
}

void LCD_Print(const char *text)
{
    while (*text != '\0')
    {
        LCD_Send((uint8_t)*text, LCD_RS);
        text++;
    }
}
