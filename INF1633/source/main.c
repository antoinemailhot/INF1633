/*
 * Projet : INF1633
 * Auteurs : Antoine Mailhot, William Lamoureux, Micael Racine-Leblanc
 * Carte cible : FRDM-KL27Z
 * Microcontroleur : MKL27Z64VLH4
 *
 * Description :
 * Integration finale de la boucle applicative non-bloquante (cycle de 5 s) :
 * - Phase de prechauffage non-bloquante avec signalisation DEL et UART ;
 * - Sequence nominale stricte :
 *   Clignotement vert -> Lecture -> Calcul -> Affichage -> Verification Seuil -> Attente ;
 * - Allocation 100 % statique (aucune fuite memoire) et supervision sans blocage ;
 * - Temperature et pression (BMP280) et affichage sur l'ecran LCD 16x2 (bus I2C1) ;
 * - DEL Rouge allumee si le CO2 ou la temperature (> 30 C) est en alerte.
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <math.h>

#include "board.h"
#include "peripherals.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "fsl_common.h"
#include "fsl_debug_console.h"

#include "config.h"
#include "system_time.h"
#include "led_driver.h"
#include "sensor_mg811.h"
#include "atom_conversion.h"
#include "co2_decision.h"
#include "co2_formatter.h"
#include "horodatage.h"
#include "i2c_bus.h"
#include "sensor_bmp280.h"
#include "lcd_i2c.h"

/* Etat d'initialisation et de prechauffage du systeme (memoire statique). */
static bool s_sensorInitialized = false;
static bool s_timeInitialized   = false;
static bool s_warmupCompleted   = false;
static bool s_bmpInitialized    = false;
static bool s_lcdInitialized    = false;

/* Timers non-bloquants statiques (zero allocation dynamique). */
static periodic_timer_t s_acquisitionTimer;
static periodic_timer_t s_warmupBlinkTimer;
static periodic_timer_t s_warmupLogTimer;
static pulse_timer_t    s_greenLedPulse;

/* Prototypes des fonctions applicatives. */
static void Init_Hardware(void);
static void Process_Warmup_Phase(void);
static void Process_CO2_Cycle(void);
static void Show_LCD_Line(uint8_t row, const char *text);

/* Variable de changement de page */
static bool changed = false;
static int page;
static float co2_affichage;
static int32_t temperature_affichage;
static uint32_t pression_affichage;
static char lcdLine_affichage[LCD_LINE_LENGTH + 1U];

/*
 * @brief Point d'entree principal du firmware.
 */
int main(void)
{
    Init_Hardware();

    /* Initialiser les timers non-bloquants de prechauffage et de cycle (5 s). */
    PeriodicTimer_Init(&s_warmupBlinkTimer, LED_WARMUP_BLINK_PERIOD_MS, true);
    PeriodicTimer_Init(&s_warmupLogTimer, SYSTEM_ACQUISITION_PERIOD_MS, true);
    PeriodicTimer_Init(&s_acquisitionTimer, SYSTEM_ACQUISITION_PERIOD_MS, true);

    while (1)
    {
        /* 1. Phase de preparation initiale (prechauffage sonde) non-bloquante */
        if (!s_warmupCompleted)
        {
            Process_Warmup_Phase();
            continue;
        }

        /* 2. Cycle nominal toutes les 5 secondes :
         *    Clignotement vert -> Lecture -> Calcul -> Affichage -> Verification Seuil -> Attente
         */
        if (PeriodicTimer_IsDue(&s_acquisitionTimer))
        {
            Process_CO2_Cycle();
        }

        /* 2.1 Choix de l'affichage entre page de temperature ou page pour le CO2*/
        if(GPIO_PinRead(BOARD_SW1_GPIO, BOARD_SW1_PIN) == 0U){
            page = 0;
            changed = true;
        }
        if(GPIO_PinRead(BOARD_SW3_GPIO, BOARD_SW3_PIN) == 0U){
            page = 1;
            changed = true;
        }

        /* Verifie quel page afficher sur le LCD */
        if(changed){
            switch(page)
            {
                case 0 : snprintf(lcdLine_affichage, sizeof(lcdLine_affichage), "%d.%dC %4uhPa",
                            (int)(temperature_affichage / 100), (int)((temperature_affichage % 100) / 10),
                            (unsigned int)(pressure / 100U));
                        Show_LCD_Line(0U, lcdLine_affichage)

                case 1 : snprintf(lcdLine_affichage, sizeof(lcdLine_affichage), "CO2:%4uppm %3um",
                            (unsigned int)(co2_affichage), (unsigned int)(SystemTime_GetSeconds() / 60U));
                        Show_LCD_Line(1U, lcdLine_affichage)
            }
        }

        /* 3. Attente non-bloquante : extinction automatique de l'impulsion DEL Verte */
        if (!PulseTimer_IsActive(&s_greenLedPulse))
        {
            Turn_Off_Green_LED();
        }
    }
}

/*
 * @brief Initialise les horloges, broches, DEL, console UART, base de temps et capteur.
 */
static void Init_Hardware(void)
{
    BOARD_InitBootClocks();
    BOARD_InitBootPins();
    BOARD_InitButtonsPins();

    /* Initialiser le pilote GPIO des DEL Verte et Rouge (eteintes au depart). */
    LED_Driver_Init();

    BOARD_InitBootPeripherals();

#ifndef BOARD_INIT_DEBUG_CONSOLE_PERIPHERAL
    BOARD_InitDebugConsole();
#endif

    PRINTF("\r\n=== INF1633 - Station de surveillance environnementale CO2 ===\r\n");

    /* Initialiser la base de temps systeme 1 ms (SysTick). */
    s_timeInitialized = SystemTime_Init();
    if (!s_timeInitialized)
    {
        Log_Printf("ERREUR : initialisation de la base de temps impossible.\r\n");
    }

    /* Initialiser le bus I2C1 partage par le BMP280 et l'ecran LCD. */
    I2C_Bus_Init();

    s_bmpInitialized = BMP280_Init();
    if (!s_bmpInitialized)
    {
        Log_Printf("ERREUR : capteur BMP280 introuvable.\r\n");
    }

    s_lcdInitialized = LCD_Init();
    if (s_lcdInitialized)
    {
        Show_LCD_Line(0U, "INF1633");
    }
    else
    {
        Log_Printf("ERREUR : ecran LCD introuvable.\r\n");
    }

    /* Initialiser le convertisseur ADC du capteur de CO2. */
    s_sensorInitialized = MG811_Init();
    if (!s_sensorInitialized)
    {
        Log_Printf("ERREUR : initialisation du capteur CO2 impossible.\r\n");
        Turn_On_Red_LED();
    }

    /* Si le temps de prechauffage est nul, passer directement en regime nominal. */
    if (CO2_DEFAULT_WARMUP_SEC == 0U)
    {
        s_warmupCompleted = true;
    }
}

/*
 * @brief Gere la periode de prechauffage de maniere non-bloquante avec
 *        clignotement rapide de la DEL Verte (250 ms) et messages UART / LCD.
 */
static void Process_Warmup_Phase(void)
{
    uint32_t elapsedSec = SystemTime_GetSeconds();
    uint32_t remainingSec;
    char lcdLine[LCD_LINE_LENGTH + 1U];

    if (elapsedSec >= CO2_DEFAULT_WARMUP_SEC)
    {
        s_warmupCompleted = true;
        Turn_Off_Green_LED();
        PeriodicTimer_Init(&s_acquisitionTimer, SYSTEM_ACQUISITION_PERIOD_MS, true);
        Log_Printf("Capteur pret : demarrage des mesures toutes les 5 secondes.\r\n");
        return;
    }

    if (PeriodicTimer_IsDue(&s_warmupBlinkTimer))
    {
        Toggle_Green_LED();
    }

    if (PeriodicTimer_IsDue(&s_warmupLogTimer))
    {
        remainingSec = CO2_DEFAULT_WARMUP_SEC - elapsedSec;
        Log_Printf(MSG_WARMUP_UART_FMT, (unsigned int)remainingSec);

        snprintf(lcdLine, sizeof(lcdLine), MSG_WARMUP_LCD_LINE2_FMT, (unsigned int)remainingSec);
        Show_LCD_Line(0U, MSG_WARMUP_LCD_LINE1);
        Show_LCD_Line(1U, lcdLine);
    }
}

/*
 * @brief Execute la sequence applicative complete a chaque cycle de 5 secondes :
 *        1. Clignotement vert
 *        2. Lecture
 *        3. Calcul
 *        4. Affichage
 *        5. Verification Seuil
 */
static void Process_CO2_Cycle(void)
{
    float voltage;
    float co2Ppm;
    co2_status_t status;
    char serialLine[CO2_FORMAT_BUFFER_MIN_SIZE];
    char lcdLine[LCD_LINE_LENGTH + 1U];
    int32_t temperature;     /* en centiemes de degre (2534 = 25.34 C) */
    uint32_t pressure;       /* en Pa (101325 = 1013.25 hPa) */
    bool tempAlert = false;

    /* Etape 1 : Clignotement vert (impulsion non-bloquante de debut de cycle) */
    Turn_On_Green_LED();
    PulseTimer_Trigger(&s_greenLedPulse, LED_PULSE_DURATION_MS);

    /* Etapes 2 et 4 pour le BMP280 : lecture, affichage UART et LCD (ligne 1),
     * puis comparaison avec le seuil de temperature (verifie a l'etape 5). */
    if (s_bmpInitialized && BMP280_Read(&temperature, &pressure))
    {
        Log_Printf("Temperature : %d.%02d C | Pression : %u.%02u hPa\r\n",
                   (int)(temperature / 100), (int)(temperature % 100),
                   (unsigned int)(pressure / 100U), (unsigned int)(pressure % 100U));

        snprintf(lcdLine, sizeof(lcdLine), "%d.%dC  %4uhPa",
                 (int)(temperature / 100), (int)((temperature % 100) / 10),
                 (unsigned int)(pressure / 100U));
        Show_LCD_Line(0U, lcdLine);
        
        temperature_affichage = temperature;
        pression_affichage = pression;

        tempAlert = (temperature > (TEMP_ALERT_THRESHOLD_C * 100));
        if (tempAlert)
        {
            Log_Printf("ALERTE : temperature superieure a %d C.\r\n", TEMP_ALERT_THRESHOLD_C);
        }
    }
    else
    {
        Log_Printf("ERREUR : lecture du BMP280 impossible.\r\n");
        Show_LCD_Line(0U, "BMP280 : erreur");
    }

    if (!s_sensorInitialized)
    {
        Log_Printf("ERREUR : capteur CO2 non initialise.\r\n");
        Turn_On_Red_LED();
        return;
    }

    /* Etape 2 : Lecture analogique (tension en volts) */
    voltage = Get_Sensor_Voltage();
    if (!isfinite(voltage) || (voltage < 0.0f))
    {
        Log_Printf("ERREUR : lecture ADC invalide.\r\n");
        Turn_On_Red_LED();
        return;
    }

    /* Etape 3 : Calcul de la concentration en ppm */
    co2Ppm = Calculate_CO2_PPM(voltage);

    co2_affichage = co2Ppm;
    
    if (!isfinite(co2Ppm))
    {
        Log_Printf("ERREUR : calcul de concentration CO2 impossible.\r\n");
        Turn_On_Red_LED();
        return;
    }

    /* Etape 4 : Affichage sur le terminal serie au format normalise */
    if (Format_CO2_Serial_Line(co2Ppm, serialLine, sizeof(serialLine)))
    {
        Log_Printf("%s", serialLine);
    }

    /* Affichage sur le LCD (ligne 2) : CO2 et minutes depuis le demarrage */
    snprintf(lcdLine, sizeof(lcdLine), "CO2:%4uppm %3um",
             (unsigned int)co2Ppm, (unsigned int)(SystemTime_GetSeconds() / 60U));
    Show_LCD_Line(1U, lcdLine);

    /* Etape 5 : Verification des seuils d'alerte :
     * - CO2 : 1000 ppm avec hysteresis 950 ppm ;
     * - Temperature : 30 C (BMP280).
     * La DEL Rouge reste allumee tant qu'une des deux alertes est active. */
    status = Evaluate_CO2_Level(co2Ppm);
    if ((status != CO2_STATUS_NORMAL) || tempAlert)
    {
        Turn_On_Red_LED();
    }
    else
    {
        Turn_Off_Red_LED();
    }
}

/*
 * @brief Affiche un texte sur une ligne du LCD (0 ou 1). Le texte est complete
 *        par des espaces pour effacer les anciens caracteres de la ligne.
 */
static void Show_LCD_Line(uint8_t row, const char *text)
{
    char line[LCD_LINE_LENGTH + 1U];

    if (!s_lcdInitialized)
    {
        return;
    }

    snprintf(line, sizeof(line), "%-16s", text);
    LCD_SetCursor(0U, row);
    LCD_Print(line);
}
