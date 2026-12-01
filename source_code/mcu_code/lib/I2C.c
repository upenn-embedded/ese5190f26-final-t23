#include "I2C.h"
#include <avr/io.h>

void i2c_init(void){
    // Set up SDA and SCL pins. External 4.7k Ohm resistors pull the lines high.
    DDRC &= ~((1 << DDC4) | (1 << DDC5));
    PORTC &= ~((1 << PORTC4) | (1 << PORTC5));
    
    // Enable the TWI0 clock.
    PRR0 &= ~(1 << PRTWI0);
    
    // Prescaler = 1.
    // SCL = F_CPU / (16 + 2 * TWBR0), (16 MHz / 100 kHz - 16) / 2 = 72.
    TWSR0 = 0;
    TWBR0 = (F_CPU / I2C_SCL - 16) / 2;
    
    // Enable TWI0. Transfers use polling without TWI interrupt.
    TWCR0 = (1 << TWEN);
}

void i2c_start(uint8_t address){
    // Set TWINT high to clear the flag, start the operation, keep TWI enabled.
    TWCR0 = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    // Wait until ready (TWCR0 set high by hardware).
    while (!(TWCR0 & (1 << TWINT)));
    
    // Send the address and R/W bit after START has completed.
    i2c_write(address);
}

void i2c_stop(void){
    // Set TWINT high to clear the flag, stop the operation, keep TWI enabled.
    TWCR0 = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
    // STOP clears TWSTO when complete but does not set TWINT.
    while (TWCR0 & (1 << TWSTO));
}

void i2c_write(uint8_t data){
    // Put awaiting byte in TWDR0.
    TWDR0 = data;
    // Set TWINT high to clear the flag and start transmission, keep TWI enabled.
    TWCR0 = (1 << TWINT) | (1 << TWEN);
    // Wait until send and ACK complete. Ignore ACK/NACK for convenience.
    while (!(TWCR0 & (1 << TWINT)));
}

uint8_t i2c_read(uint8_t ack){
    // Set TWINT high to clear the flag, keep TWI enabled.
    uint8_t control = (1 << TWINT) | (1 << TWEN);
    // ACK all bytes except the final byte of the transmission.
    if (ack){
        control |= (1 << TWEA);
    }
    TWCR0 = control;
    // Wait until read and ACK complete. The read byte is stored in TWDR0.
    while (!(TWCR0 & (1 << TWINT)));
    
    return TWDR0;
}
