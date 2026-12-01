#ifndef I2C_H
#define I2C_H

#include <stdint.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define I2C_SCL 100000UL

// ATmega328PB TWI0, PC4 = SDA, PC5 = SCL.
// Use external 4.7k Ohm pull-up resistors on both lines.
void i2c_init(void);

// Send START, then the 8-bit address: (7-bit address << 1) | R/W.
// R/W = 0 for write and 1 for read. Also supports repeated START.
void i2c_start(uint8_t address);
void i2c_stop(void);
void i2c_write(uint8_t data);

// ack = 1 to request another byte and 0 to finish the read with NACK.
uint8_t i2c_read(uint8_t ack);

#endif
