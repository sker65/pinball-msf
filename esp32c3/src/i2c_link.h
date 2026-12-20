#pragma once
#include <stdint.h>

// I2C-Slave an I2C_ADDRESS. Schreibzugriffe werden zu Cmd in die
// Warteschlange gelegt; ein Lesezugriff liefert das Statuswort.
bool i2cBegin();
void i2cSetStatus(uint16_t status);
uint32_t i2cMessages();
uint32_t i2cBadMessages();
