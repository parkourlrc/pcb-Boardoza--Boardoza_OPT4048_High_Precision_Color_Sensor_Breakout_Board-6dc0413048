# Boardoza OPT4048 Color Sensor Breakout Board

The **Boardoza OPT4048 Color Sensor Breakout Board** is a high-precision optical sensing solution designed for accurate ambient light and color measurement. Based on the **Texas Instruments OPT4048**, it provides high-resolution color sensing, ambient lux measurement, and correlated color temperature (CCT) calculation. Its advanced 26-bit measurement architecture and automatic full-scale range detection allow it to accurately measure both very low and very high light levels without requiring manual calibration or range switching.

Designed for reliable operation in demanding environments, the OPT4048 features excellent infrared rejection, making it suitable for use behind dark or tinted optical covers. The board supports continuous and one-shot measurement modes, programmable conversion times, threshold detection, interrupt generation, CRC-protected(Cyclic Redundancy Check) data, and a high-speed I²C interface for dependable data acquisition. These features make it ideal for **smart lighting, automatic display brightness control, camera white balance, environmental monitoring, medical devices, and industrial optical sensing applications**.


| Front Side | Back Side |
|:---:|:---:|
| ![OPT4048 Front](./assets/OPT4048DTSR%20Front.png) | ![OPT4048 Back](./assets/OPT4048DTSR%20Back.png) |

---

## Key Features

- **High-Precision Color Measurement:** Measures ambient light and color with high accuracy using the CIE color space.
- **Wide Dynamic Range:** Automatically adapts to changing light conditions without requiring manual gain adjustments.
- **Excellent Infrared Rejection:** Delivers reliable measurements even behind smoked or dark optical covers.
- **Ambient Lux Measurement:** Provides accurate lux values for lighting control and environmental sensing.
- **Flexible Measurement Modes:** Supports both continuous and one-shot conversions.
- **Programmable Interrupts:** Easily detect threshold events for responsive embedded applications.
- **Fast I²C Interface:** Supports high-speed communication for real-time sensing applications.
- **Industrial-Grade Performance:** Suitable for smart lighting, display control, imaging systems, and optical monitoring.

---

## Technical Specifications

**Model:** OPT4048   
**Manufacturer:** Boardoza   
**Manufacturer IC:** Texas Instruments   
**Supply Voltage:** 3.3V – 5V  
**I/O Logic Level:** 3.3V  
**Functions:** Ambient light sensing, lux measurement, chromaticity measurement, CCT calculation, color sensing  
**Interface:** I²C (Up to 2.6 MHz Fast-mode Plus)  
**Operating Current:** Typical 24 µA (for sensor only)  
**Standby Current:** Typical 2 µA  (for sensor only)  
**Dynamic Range:** 26-bit  
**Measurement Range:** Up to 144,284 lux  
**Conversion Time:** 600 µs – 800 ms (Programmable)  
**Measurement Modes:** Continuous and One-shot  
**Interrupt Support:** Programmable threshold interrupt  
**Data Integrity:** CRC protected registers with sample counter  
**Operating Temperature:** -40°C to +85°C  
**Board Dimensions:** 20mm × 20mm

---

## Board Pinout

### ( J1 ) I²C Connector

| Pin Number | Pin Name | Description |
|:---:|:---:|---|
| 1 | VIN | Power Supply (3.3V–5V) |
| 2 | INT | Open-drain Interrupt Output |
| 3 | SDA | I²C Serial Data |
| 4 | SCL | I²C Serial Clock |
| 5 | GND | Ground |

---

## Board Dimensions

<img src="./assets/OPT4048DTSR Dimensions.png" alt="OPT4048 Board Dimensions" width="430"/>

---

## Step Files

[Boardoza OPT4048.step](./assets/OPT4048DTSR%20Step.step)

---

## Datasheet

[OPT4048 Datasheet.pdf](./assets/OPT4048DTSR%20Datasheet.pdf)  
[TLV73333 Datasheet.pdf](./assets/TLV73333%20Datasheet.pdf)

---

## Version History

- V1.0.0 - Initial Release

---

## Support

- If you have any questions or need support, please contact **support@boardoza.com**

---

## **License**

This repository contains both hardware and software components:

### **Hardware Design**

[![CC BY-SA 4.0][cc-by-sa-shield]][cc-by-sa]

All hardware design files are licensed under [Creative Commons Attribution-ShareAlike 4.0 International License][cc-by-sa].

[cc-by-sa]: http://creativecommons.org/licenses/by-sa/4.0/
[cc-by-sa-shield]: https://img.shields.io/badge/License-CC%20BY--SA%204.0-lightgrey.svg

### **Software/Firmware**

[![BSD-3-Clause][bsd-shield]][bsd]

All software and firmware are licensed under [BSD 3-Clause License][bsd].

[bsd]: https://opensource.org/licenses/BSD-3-Clause
[bsd-shield]: https://img.shields.io/badge/License-BSD%203--Clause-blue.svg
