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


## NACK After the Last Byte

If the controller sent an ACK after the last byte, the target would start sending another byte and might hold SDA LOW. The controller could then not create a STOP condition. The NACK tells the target to stop sending and to release the SDA line.

## Time for a Register Read

Every byte needs nine clock pulses. Reading two bytes from a register puts five bytes on the bus: the address with the write bit, the register number, the address with the read bit and the two data bytes. This takes 5 x 9 = 45 clock pulses, not counting the START, repeated START and STOP conditions. At 100 kHz this is about 0.45 ms, and at 400 kHz it is about 0.11 ms.

## Speed Modes in Detail

The speed modes differ in more than the clock speed. Each mode also sets a limit for the capacitance of the bus, for the time the lines may take to rise from LOW to HIGH, and for the current that the devices must be able to sink.

| Mode | Maximum speed | Maximum bus capacitance | Maximum rise time | Sink current |
|---|---|---|---|---|
| Standard | 100 kbit/s | 400 pF | 1000 ns | 3 mA |
| Fast | 400 kbit/s | 400 pF | 300 ns | 3 mA |
| Fast-mode Plus | 1 Mbit/s | 550 pF | 120 ns | 20 mA |

High-speed mode reaches 3.4 Mbit/s. It starts with a special entry sequence, it limits the bus capacitance to 100 pF at the full speed, and it uses a current-source pull-up. Ultra-fast mode reaches 5 Mbit/s, but it works differently from the other modes. It uses push-pull drivers instead of pull-up resistors, and it can only send data from the controller to the target.

## Choosing the Speed

The values in the table are maximum values. The real data rate is lower, because every transfer also contains START and STOP conditions, address bytes and ACK bits, and a target may stretch the clock. The controller sets the clock, but every device on the bus must support that speed, so the bus is run at the speed of the slowest device. Fast-mode Plus devices also work in Fast mode, but High-speed and Ultra-fast mode need special support in the devices and in the controller.

## Why the Rise Time Limit Becomes Shorter

When the clock becomes faster, its period becomes shorter, so the line has less time to rise. This is why the maximum rise time falls from 1000 ns in Standard mode to 300 ns in Fast mode and 120 ns in Fast-mode Plus. How fast a line rises depends on the pull-up resistor and on the capacitance of the bus.

## Bus Capacitance

Every part that is connected to a line adds capacitance, and the total is called the bus capacitance (Cb). Each device pin adds up to about 10 pF, PCB traces and connectors add a few pF each, and cables add tens of pF per metre, so long cables use up a large part of the allowed capacitance. The limit is 400 pF for Standard and Fast mode and 550 pF for Fast-mode Plus. This limit is the main reason why a real bus cannot carry all 112 usable addresses.

## Largest Pull-up Resistor

When a device releases a line, the pull-up resistor has to charge the bus capacitance, so the voltage rises slowly and does not jump to HIGH. The standard measures the rise time (tr) from 30% to 70% of the supply voltage VDD. It is calculated as `tr = 0.8473 x Rp x Cb`, so a larger resistor gives a longer rise time. Every mode has a maximum rise time, which gives the largest allowed resistor: `Rp(max) = tr(max) / (0.8473 x Cb)`.

## Smallest Pull-up Resistor

When a device pulls the line LOW, it must sink the current that flows through the pull-up resistor and still bring the line down to a valid LOW level of at most 0.4 V. A device can sink 3 mA in Standard and Fast mode and 20 mA in Fast-mode Plus. The smallest allowed resistor is therefore `Rp(min) = (VDD - 0.4 V) / IOL`, where IOL is the sink current.

## Example

Take a 3.3 V bus in Fast mode with a bus capacitance of 100 pF. The largest resistor is 300 ns / (0.8473 x 100 pF) = 3.54 kΩ, and the smallest is (3.3 V - 0.4 V) / 3 mA = 0.97 kΩ. Every value between these two limits works, and 2.2 kΩ is a common choice. If the same bus is used in Standard mode with the maximum capacitance of 400 pF, the largest resistor becomes 1000 ns / (0.8473 x 400 pF) = 2.95 kΩ, so 2.2 kΩ still fits.

The picture shows the effect on the 100 pF bus. With 2.2 kΩ the line rises in 186 ns, but with 4.7 kΩ it needs 398 ns, which is too slow for Fast mode. As a rule of thumb for 3.3 V, 4.7 kΩ suits 100 kHz on a short bus, 2.2 kΩ suits 400 kHz and about 1 kΩ suits 1 MHz. The chosen value should always be checked with the formulas or with an oscilloscope.

![Rise time and usable range of the pull-up resistor](images/I2C_Frame_format.png)

## Effect of the Resistor Value

A smaller resistor gives faster edges and better protection against noise, but it uses more power, because current flows through it whenever the line is LOW. For example, 3.3 V across 2.2 kΩ gives 1.5 mA. It is also harder for a device to pull the line down to a clean LOW. A larger resistor uses less power and is easier for the devices, but the edges become slower and the line is more sensitive to noise.

## Pull-ups on Several Modules

Many modules carry their own pull-up resistors. When several of these modules are connected to one bus, their resistors are in parallel, so the total resistance becomes smaller. For example, five modules with 10 kΩ each give 2 kΩ in total. This may be acceptable, or it may be too small. A clean design has only one pair of pull-ups for the whole bus.


## Timing Parameters

The I2C specification defines minimum times so that every device can recognise a START condition, a STOP condition and each data bit reliably. A setup time is the time for which a signal must be stable before a clock edge, and a hold time is the time for which it must stay stable after a clock edge. The table lists the main parameters for Standard mode, Fast mode and Fast-mode Plus. All values are minimum values, except the rise and fall times, which are maximum values.

![Timing parameters around START, one data bit and STOP](images/I2C_Timing.png)

| Parameter | Meaning | Standard | Fast | Fast-mode Plus |
|---|---|---|---|---|
| tHD;STA | Hold time of the START condition, until SCL falls | 4.0 µs | 0.6 µs | 0.26 µs |
| tLOW | Low period of SCL | 4.7 µs | 1.3 µs | 0.5 µs |
| tHIGH | High period of SCL | 4.0 µs | 0.6 µs | 0.26 µs |
| tSU;STA | Setup time of a repeated START condition | 4.7 µs | 0.6 µs | 0.26 µs |
| tHD;DAT | Hold time of SDA after SCL falls | 0 | 0 | 0 |
| tSU;DAT | Setup time of SDA before SCL rises | 250 ns | 100 ns | 50 ns |
| tSU;STO | Setup time of the STOP condition | 4.0 µs | 0.6 µs | 0.26 µs |
| tBUF | Bus free time between a STOP and the next START | 4.7 µs | 1.3 µs | 0.5 µs |
| tr, tf (maximum) | Rise time and fall time | 1000 ns, 300 ns | 300 ns, 300 ns | 120 ns, 120 ns |

The low period, the high period and the two edges together make up the clock period. At 400 kHz the period is 2.5 µs. The low period of 1.3 µs and the high period of 0.6 µs use 1.9 µs, so only 0.6 µs remain for the rising edge and the falling edge. This is the reason for the limit of 300 ns for each edge in Fast mode.

Devices for Fast mode and the faster modes have an input filter that removes spikes of up to 50 ns, and their inputs are Schmitt triggers, which prevent several transitions on a slow edge. A target must also keep SDA valid long enough around the falling edge of SCL, and devices usually provide an internal hold time of a few hundred nanoseconds for this purpose.

If the timing registers of the microcontroller are not set correctly, setup and hold times are violated and devices miss bits, even though the clock frequency looks correct. A logic analyser can show timing only with the resolution of its sampling period. At a sampling rate of 4 MHz one sample lasts 250 ns, so setup and hold times of this size or smaller must be measured with a scope.

## Voltage Levels

The I2C specification gives the voltage levels as a fraction of the supply voltage VDD of each device. An input reads LOW when the voltage is below 0.3 × VDD and HIGH when it is above 0.7 × VDD. The output of a device must pull the line down to 0.4 V or less at the rated sink current. The gap between the output level and the input threshold is the noise margin.

For a device that is supplied with 3.3 V, the input is LOW below 0.99 V and HIGH above 2.31 V. For a device that is supplied with 5 V, the input is HIGH only above 3.5 V. A HIGH level of 3.3 V is therefore not enough for such a device, unless its datasheet specifies a lower input threshold.

## Level Shifting

Devices on one bus can use different supply voltages, for example a 3.3 V microcontroller with a 5 V sensor, or a 1.8 V device with a 3.3 V device. Because the lines are open-drain, a level shifter for I2C is simple, but it must work in both directions. A push-pull level shifter with a fixed direction, such as the 74LVC245, cannot be used, because the direction of the data on SDA changes during a transfer.

![Level shifter with one N-MOSFET for each line](images/I2C_LevelShifter.png)

The classic circuit uses one N-channel MOSFET for each line, for example a BSS138. The gate is connected to the low-voltage supply, the source to the low-voltage side of the line and the drain to the high-voltage side. Each side has its own pull-up resistor to its own supply voltage. The circuit has three states. When both sides are idle, each pull-up resistor gives its own HIGH level and the MOSFET is off. When a device on the low-voltage side pulls the line LOW, the gate-source voltage rises, the MOSFET turns on and the high-voltage side is pulled LOW too. When a device on the high-voltage side pulls the line LOW, the body diode of the MOSFET first pulls the low-voltage side down, then the gate-source voltage rises, the MOSFET turns on and both sides are LOW.

Ready-made devices are also available, for example the PCA9306, which is a dual bidirectional I2C level shifter, and the TXS0102, which changes its direction automatically. A level shifter can be avoided if the 5 V device accepts a 3.3 V HIGH level. In this case a pull-up resistor to 3.3 V on the whole bus is enough, but the limits in the datasheet must be checked first.

## Bus Recovery

A bus can get stuck when the microcontroller is reset, or a disturbance occurs, while a target is in the middle of sending a byte. The target keeps waiting for the clock pulses that finish the byte and holds SDA LOW, so the bus looks busy and the controller cannot create a START condition. Resetting the I2C peripheral of the controller does not help, because the line is held by the target.

![Bus recovery with clock pulses](images/I2C_BusRecovery.png)

The bus recovery routine gives the target the clock pulses that it is waiting for. It has five steps.

1. Switch the SCL and SDA pins from the I2C peripheral to GPIO outputs in open-drain mode.
2. Release SCL and check that it is HIGH. If SCL stays LOW, the cause is a hardware fault or a target that stretches the clock, and clock pulses cannot help.
3. Toggle SCL up to nine times, because one byte and its ACK bit need nine clock pulses. Read SDA after each pulse and stop as soon as SDA is HIGH.
4. Generate a STOP condition. Pull SDA LOW while SCL is LOW, release SCL, and then release SDA.
5. Switch the pins back to the I2C peripheral and initialise it again, including the clearing of its error flags.

The routine belongs in the error path of the driver, so that after a failed transfer or a timeout it runs before the next attempt. If the target has a reset pin, connecting this pin to a GPIO of the microcontroller allows the driver to reset the target directly. A target that follows the SMBus rules also resets its interface when SCL stays LOW for more than about 35 ms.

## Address Clashes and Multiplexers

Two devices on one bus must not have the same address. If a design needs several identical sensors, for example three sensors that are fixed at the address 0x68, there are several solutions. The table lists them from the simplest to the most flexible.

| Solution | How it works | Limit |
|---|---|---|
| Address pins | Pins such as A0, A1 and A2 are connected to GND or VDD to select the address | Only a few addresses are possible for one chip |
| Part variant | Some parts exist in versions with different addresses | The right versions must be available |
| Software address | Some chips allow the address to be set by a register or by an enable pin at start-up | More firmware and a fixed sequence at start-up |
| I2C multiplexer | A chip such as the TCA9548A connects one of eight downstream buses at a time | An extra chip, and the channel must be selected |
| Second I2C bus | Another I2C peripheral of the microcontroller is used | More pins are needed |
| Address translator | A chip such as the LTC4316 changes the addresses on one bus segment | An extra chip |

![I2C multiplexer for identical sensors](images/I2C_Multiplexer.png)

The TCA9548A has its own address between 0x70 and 0x77 and a control register of one byte. Each bit of this register switches one of the eight channels on. More than one channel can be on at the same time, but identical addresses clash again if the sensors are on channels that are on together. With eight multiplexers on one bus, 64 channels are possible. Every channel is a separate bus segment, so the multiplexer also divides the bus capacitance, and a channel can even run at a different voltage if suitable parts are used. A typical firmware error is to forget to select the channel before the communication with a sensor, or to leave a wrong channel selected after an error.

## Bus Voltage and Address in the Project

In the test of this project, the MAX30102 module was powered from the 5 V pin of the board, and the 1V8 and 3V3 solder pads of the module were left open. The pull-up resistors of the Discovery board on PB6 and PB9 pulled SDA and SCL up, and the bus ran at 100 kHz with zero errors. The lines can only be pulled up to the supply voltage that the pull-up resistors are connected to, so the voltage of the bus is decided by the place where the pull-ups are connected. If a module with its own pull-up resistors is added later, it must be checked to which voltage these resistors are connected.

The MAX30102 has the fixed address 0x57 and no address pins, so it cannot clash with another device as long as no second device uses 0x57. A second sensor with a different address can be connected to the same two wires without a multiplexer. Only a second MAX30102 would need one of the solutions from the table.

The logic analyser capture of the project was recorded at a sampling rate of 4 MHz while the bus ran at 100 kHz, so each clock period contains 40 samples. This is enough to decode the START condition, the addresses and the ACK bits. It is not enough to measure setup and hold times, because one sample lasts 250 ns.
