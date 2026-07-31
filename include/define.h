#ifndef DEFINE_H
#define DEFINE_H

#include <stdint.h>

/*****************************************************************************
 * VENDOR & PRODUCT CODES
 ****************************************************************************/

#define VENDOR_BECKHOFF 0x00000002

// Product Codes for connected hardware
#define PRODUCT_EK1100  0x044c2c52 // Pos 0: Bus Coupler
#define PRODUCT_EL5101  0x13ed3052 // Pos 1: Incremental Encoder 5V
#define PRODUCT_EL5072  0x13d03052 // Pos 2: Inductive Sensor Interface (LVDT)
#define PRODUCT_EL2008  0x07d83052 // Pos 3: 8-Ch Digital Output 24V
#define PRODUCT_EL3008  0x0bc03052 // Pos 4: 8-Ch Analog Input +/-10V
#define PRODUCT_EL3356  0x0d1c3052 // Pos 5: 1-Ch Analog Resistor Bridge

/*****************************************************************************
 * EXACT HARDWARE PDO MAPPING DEFINITIONS
 ****************************************************************************/

// Slave 1: EL5101 Incremental Encoder
#define PDO_EL5101_COUNTER_INDEX     0x6000
#define PDO_EL5101_COUNTER_SUBINDEX  0x02
#define PDO_EL5101_COUNTER_BITS      16

// Slave 2: EL5072 LVDT Inductive Sensor
#define PDO_EL5072_LVDT_INDEX        0x6001
#define PDO_EL5072_LVDT_SUBINDEX     0x01
#define PDO_EL5072_LVDT_BITS         32

// Slave 3: EL2008 Digital Output Channel 1
#define PDO_EL2008_DO1_INDEX         0x7000
#define PDO_EL2008_DO1_SUBINDEX      0x01
#define PDO_EL2008_DO1_BITS          1

// Slave 4: EL3008 Analog Input Channel 1
#define PDO_EL3008_AI1_INDEX         0x6000
#define PDO_EL3008_AI1_SUBINDEX      0x11
#define PDO_EL3008_AI1_BITS          16

// Slave 5: EL3356 Resistor Bridge / Strain Value
#define PDO_EL3356_STRAIN_INDEX      0x6000
#define PDO_EL3356_STRAIN_SUBINDEX   0x11
#define PDO_EL3356_STRAIN_BITS       32

/*****************************************************************************
 * APPLICATION TIMING CONSTANTS
 ****************************************************************************/

#define ECAT_CYCLE_TIME_US   1000  // 1ms cyclic loop
#define TELEMETRY_INTERVAL  1000  // Print telemetry every 1000 cycles (1 sec)
#define TOGGLE_INTERVAL     500   // Toggle output bit every 500 cycles (500ms)

#endif // DEFINE_H
