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

![I2C bus](images/I2C_Bus.png)

## The Two Lines in Detail

The controller generates the clock on the SCL line, and every device uses this clock to read the data at the correct moment. The SDA line carries data in both directions. The device that is sending data is called the transmitter, and the device that is reading it is called the receiver. When the controller reads from a sensor, the sensor is the transmitter and the controller is the receiver.

## Why a Normal Output Cannot Be Used

A normal digital output, called a push-pull output, can drive a wire either HIGH or LOW. This causes a problem when many devices share one wire. If one device drives the line HIGH while another drives it LOW, a short circuit is created between the supply and ground, which can damage the devices.

## Open-Drain Output

I2C solves this problem with open-drain outputs. An open-drain output can do only two things: it can pull the line LOW by connecting it to ground, or it can release the line. No device ever drives the line HIGH.

## Pull-up Resistors

Each line is connected to the supply voltage (Vdd) through a resistor called a pull-up resistor. When all devices release the line, this resistor pulls it HIGH. Both SDA and SCL need a pull-up resistor, and the bus does not work without them.

![Open-drain outputs sharing one I2C line](images/I2C_OpenDrain.png)

## Wired-AND Behaviour

The line stays HIGH only when every device releases it. If even one device pulls it LOW, the whole line becomes LOW. This is called wired-AND behaviour.

| Device A | Device B | Line |
|---|---|---|
| Released | Released | HIGH (1) |
| Pulls low | Released | LOW (0) |
| Released | Pulls low | LOW (0) |
| Pulls low | Pulls low | LOW (0) |

## Effects of This Design

Open-drain outputs allow many devices to share the same lines safely. They also make acknowledgement, clock stretching and arbitration possible, which will be explained later. The disadvantage is that the line rises slowly, because it is charged through the resistor. This limits the maximum speed of the bus.

## Bus Idle State

When no device is using the bus, both SDA and SCL are HIGH. This is called the idle state.

## START and STOP Conditions

Every communication begins with a START condition and ends with a STOP condition, and only the controller creates them. A START condition occurs when SDA changes from HIGH to LOW while SCL is HIGH. A STOP condition occurs when SDA changes from LOW to HIGH while SCL is HIGH.

## Data Transfer Rule

SDA may change only while SCL is LOW. While SCL is HIGH, SDA must remain stable because the receiver reads the bit during this time. START and STOP are the only exceptions to this rule.

## Byte Format

Data is transferred one byte at a time, and the most significant bit (MSB) is sent first. Each byte needs nine clock pulses. Eight pulses carry the data bits, and the ninth pulse is used for the acknowledgement.

## ACK and NACK

Before the ninth clock pulse, the sender releases the SDA line. If the receiver pulls SDA LOW, it is called an acknowledge (ACK), which means the byte was received. If SDA stays HIGH, it is called a not acknowledge (NACK).

A NACK after the address byte means that no device has that address or that the device is busy. During a write, a target sends a NACK when it cannot accept more data. During a read, the controller sends a NACK after the last byte to tell the target to stop sending.

![I2C START, address byte, ACK and STOP](images/I2C_Byte.png)

The diagram shows the controller sending the address 0x68 with the write bit, followed by an ACK from the target.

## Address Byte

After the START condition, the controller sends one byte that selects the target and tells it what will happen next. The first seven bits are the address of the target, and the last bit is the R/W bit. If the R/W bit is 0, the controller will write data to the target. If it is 1, the controller wants to read data from the target.

For example, a target with the address 0x68 is written to with the byte 0xD0 and read from with the byte 0xD1. These values are the address shifted left by one bit, with the R/W bit added at the end.

![The I2C address byte for a write and a read](images/I2C_AddressByte.png)

## Selecting a Target

Every target on the bus receives the address byte, but only the target whose address matches sends an ACK. The other targets ignore the rest of the transfer until the next START condition.

Chip makers fix the upper bits of the address and provide one to three address pins, called A0, A1 and A2. These pins allow several identical chips to share one bus. For example, an EEPROM of the 24Cxx family has the fixed part 1010 and three address pins, so its address can be anything from 0x50 to 0x57.

## 7-bit and 8-bit Address Notation

Documents write the address in two different ways. Many libraries and tools, such as the Arduino Wire library and the Linux I2C tools, use the 7-bit address, for example 0x68. Some datasheets and the STM32 HAL functions use the 8-bit form, for example 0xD0, which is the 7-bit address shifted left by one bit. Using the wrong form makes the target look as if it is missing, because the controller then sends a different address.

If a datasheet shows two addresses that differ only in the last bit, such as 0xD0 and 0xD1, it uses the 8-bit form. Shifting such an address right by one bit gives the 7-bit address.

## Number of Addresses

Seven bits give 128 addresses, but some of them are reserved for special purposes. This leaves 112 usable addresses, from 0x08 to 0x77. Two devices with the same address cannot work on the same bus. For example, the MPU-6050 and the DS3231 can both be at 0x68, so they clash if they are connected together.

## Writing to a Register

Most I2C devices contain internal registers, and every register has its own number. To write to a register, the controller sends a START condition, followed by the address byte with the R/W bit set to 0, and the target sends an ACK. The controller then sends the register number, and the target sends an ACK. Next, the controller sends the data byte, and the target sends an ACK. The controller ends the transfer with a STOP condition.

Many devices move to the next register automatically after each data byte, so several bytes can be written in one transfer. The datasheet of the device says whether it does this.

## Reading from a Register

A device has many registers, so the controller must first tell it which register to read. This is done with a write. The controller sends a START condition, the address byte with the R/W bit set to 0, and the register number, and the target acknowledges both bytes.

The controller now has to change the direction of the transfer from write to read. For this it sends a repeated START condition, written Sr, instead of a STOP condition followed by a new START condition. A repeated START works like a normal START, but the bus is never released, so no other controller can take it between the two parts.

After the repeated START, the controller sends the address byte again, this time with the R/W bit set to 1, and the target sends an ACK. The target then sends the data bytes. The controller sends an ACK after every byte except the last one. After the last byte it sends a NACK and then creates a STOP condition.

The diagram below shows both transfers for a target at the address 0x68. In the first one, the controller writes the value 0x01 into register 0x6B. In the second one, it reads two bytes starting from register 0x3B. The blue boxes are sent by the controller and the orange boxes are sent by the target.

![Register write and register read](images/I2C_Transactions.png)

## NACK After the Last Byte

If the controller sent an ACK after the last byte, the target would start sending another byte and might hold SDA LOW. The controller could then not create a STOP condition. The NACK tells the target to stop sending and to release the SDA line.

## Time for a Register Read

Every byte needs nine clock pulses. Reading two bytes from a register puts five bytes on the bus: the address with the write bit, the register number, the address with the read bit and the two data bytes. This takes 5 x 9 = 45 clock pulses, not counting the START, repeated START and STOP conditions. At 100 kHz this is about 0.45 ms, and at 400 kHz it is about 0.11 ms.
