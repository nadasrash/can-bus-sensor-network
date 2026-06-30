# Two-Node CAN Bus Network with Sensor Diagnostics

A two-node Controller Area Network built on Arduino, modelling an automotive
sensor-to-display subsystem. A Sensor ECU reads temperature and humidity and
broadcasts them over a CAN bus to a Display ECU, which decodes the frame and
shows the readings on an LCD. Includes a documented message layout, a sensor
health/status byte, runtime fault detection, and a temperature-warning buzzer.

Prototyped on Arduino with a documented path to STM32.

## Overview

- Protocol: CAN 2.0A @ 500 kbps
- Transmitter (Sensor ECU): Arduino Nano + DHT11 + MCP2515
- Receiver (Display ECU): Arduino Nano + MCP2515 + 16x2 I2C LCD + buzzer
- Buses used: CAN (between nodes), SPI (MCU to MCP2515), I2C (MCU to LCD),
  and the DHT11's own one-wire protocol

Each Nano speaks only SPI and I2C natively; the MCP2515 acts as the CAN
controller + transceiver, turning SPI frames into differential CAN signals.

## Wiring

MCP2515 to Nano (both nodes): VCC->5V, GND->GND, CS->D10, SO->D12, SI->D11,
SCK->D13, INT->D2.

DHT11 to Nano (transmitter): +->5V, DATA->A0, -->GND.

I2C LCD to Nano (receiver): VCC->5V, GND->GND, SDA->A4, SCL->A5.

Buzzer to Nano (receiver): +->D3, -->GND.

CAN bus between nodes: CANH<->CANH, CANL<->CANL, and a shared GND between the
two breadboards (required). The J1 termination jumper is fitted on both
MCP2515 modules.

## CAN Message

Message SENSOR_DATA, ID 0x036, DLC 8, sent once per second from the Sensor ECU
to the Display ECU.

Byte layout:

  - data[0] = humidity     (uint8, 0-100, % RH)
  - data[1] = temperature  (uint8, 0-125, deg C)
  - data[2] = status byte  (flags, see below)
  - data[3..7] = reserved for future signals

Status byte (data[2]) bits:

  - bit 0 = SENSOR_OK       (both readings valid and fresh)
  - bit 1 = HUMIDITY_VALID  (humidity read succeeded)
  - bit 2 = TEMP_VALID      (temperature read succeeded)
  - bit 3 = TEMP_WARNING    (temperature above threshold, 35 C)

## How it works

The transmitter reads the DHT11, validates each reading (not NaN), and uses a
millis() freshness timeout to mark the sensor faulted if no valid reading
arrives within 3 seconds. It packs humidity, temperature, and the status byte
into the frame and sends it.

The receiver decodes the frame and checks the SENSOR_OK flag: if set, it shows
the readings on the LCD; if not, it shows a fault message instead of misleading
zeros. It also reacts to the TEMP_WARNING flag by sounding the buzzer. The
threshold is evaluated on the sensor node and sent as a flag, so the display
node just reacts to it.

This solves a real ambiguity: a dead DHT11 returns 0, which is otherwise
indistinguishable from a genuine 0% reading. The status byte lets the receiver
tell a valid zero from a sensor fault.

Libraries: autowp-mcp2515, Adafruit DHT sensor library, LiquidCrystal_I2C.

## Limitations and future work

- The DHT11 driver can return the last good reading when a fresh read fails
  silently. The freshness timeout catches dropped reads, but not a plausible
  cached value reported with no error.
- The two-node bus generalises to more nodes with message-ID prioritisation.
- Planned: port a node to STM32 (native bxCAN + MCP2551 transceiver) and add a
  simple UDS-style diagnostic service.

