# I2C (Inter-Integrated Circuit)

## Introduction

I2C is a synchronous, two-wire serial communication
protocol used for communication between multiple
devices.

## Overview

I2C stands for Inter-Integrated Circuit and is pronounced "I-squared-C". Philips Semiconductors, now known as NXP, developed it in 1982. It is used to connect a microcontroller with other chips on the same circuit board. These chips share the same wires, so the microcontroller needs very few pins.

## Signal Lines

I2C uses two signal wires. The Serial Data line (SDA) carries the data. The Serial Clock line (SCL) carries the clock signal, which sets the timing for every bit. All connected devices must also share a common ground.

## Type of Communication

I2C is a serial and synchronous protocol. Serial means that data is sent one bit at a time, and synchronous means that a clock signal is sent along with the data. It is also half-duplex, so data travels in only one direction at any moment.

## Controller and Target

The device that starts the communication and generates the clock is called the controller. A device that responds to the controller is called a target. Older documents use the names master and slave for these two roles.

## Addressing and Acknowledgement

Each target has its own address, which is usually 7 bits long, although 10-bit addresses are also possible. The controller sends this address to select the device it wants to communicate with. After every byte, the receiver sends an acknowledge (ACK) bit to confirm that it has received the data. Ultra-fast mode is the only exception, as it does not use this bit.

## Speed Modes

I2C supports several speeds. Standard mode and Fast mode are the most commonly used.

| Mode | Maximum speed |
|---|---|
| Standard | 100 kbit/s |
| Fast | 400 kbit/s |
| Fast-mode Plus | 1 Mbit/s |
| High-speed | 3.4 Mbit/s | 
| Ultra-fast | 5 Mbit/s |

Ultra-fast mode can only send data from the controller to the target.

## Applications

I2C is designed for short distances. It is widely used with temperature, pressure and motion sensors, EEPROM memory, real-time clocks, small displays, data converters and power management chips.

## I2C Bus Diagram

![I2C bus](images/I2C_Overview.png)
