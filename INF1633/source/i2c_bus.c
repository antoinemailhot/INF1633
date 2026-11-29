/*
 * Projet : INF1633
 * Module : i2c_bus
 * Description : Fonctions de lecture/ecriture I2C basees sur le pilote fsl_i2c du SDK.
 */

#include "i2c_bus.h"

#include "fsl_clock.h"
#include "fsl_i2c.h"
#include "pin_mux.h"

#define I2C_BUS_BAUDRATE_HZ  100000U

void I2C_Bus_Init(void)
{
    i2c_master_config_t config;

    /* PTD6 -> I2C1_SDA et PTD7 -> I2C1_SCL (fonction generee par l'outil Pins). */
    BOARD_InitACCEL_I2CPins();

    I2C_MasterGetDefaultConfig(&config);
    config.baudRate_Bps = I2C_BUS_BAUDRATE_HZ;
    I2C_MasterInit(I2C1, &config, CLOCK_GetFreq(I2C1_CLK_SRC));
}

/* Transfert commun : start, adresse, (registre), donnees, stop. */
static bool I2C_Bus_Transfer(uint8_t address, i2c_direction_t direction,
                             uint8_t reg, uint8_t regSize,
                             uint8_t *data, uint32_t length)
{
    i2c_master_transfer_t xfer = {0};

    xfer.slaveAddress   = address;
    xfer.direction      = direction;
    xfer.subaddress     = reg;
    xfer.subaddressSize = regSize;
    xfer.data           = data;
    xfer.dataSize       = length;
    xfer.flags          = kI2C_TransferDefaultFlag;

    return (I2C_MasterTransferBlocking(I2C1, &xfer) == kStatus_Success);
}

bool I2C_Bus_WriteReg(uint8_t address, uint8_t reg, uint8_t *data, uint32_t length)
{
    return I2C_Bus_Transfer(address, kI2C_Write, reg, 1U, data, length);
}

bool I2C_Bus_ReadReg(uint8_t address, uint8_t reg, uint8_t *data, uint32_t length)
{
    return I2C_Bus_Transfer(address, kI2C_Read, reg, 1U, data, length);
}

bool I2C_Bus_Write(uint8_t address, uint8_t *data, uint32_t length)
{
    return I2C_Bus_Transfer(address, kI2C_Write, 0U, 0U, data, length);
}
