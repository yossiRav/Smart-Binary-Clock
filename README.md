# Smart Binary Clock (ESP32)

A sleek, 3D-printed binary clock that synchronizes time via Wi-Fi (NTP) and features an RTC backup for precision.



## Overview
This project is a functional piece of "geek art" that combines 3D printing, electronics, and embedded programming. It is designed to be both an aesthetic desk accessory and an educational tool for teaching binary logic.

## Features
* **Automatic Time Sync:** Connects to NTP servers via Wi-Fi to fetch accurate time.
* **Hardware RTC Backup:** Integrated DS3231 support to maintain time during power outages or lack of internet.
* **Professional Enclosure:** Custom-designed matte black case, optimized for the Bambu Lab A1 printer.
* **Energy Efficient:** Wi-Fi is disabled after synchronization to save power and reduce electronic noise.

## How to Read This Clock
The LEDs are organized into three vertical columns: **Hours (Left)**, **Minutes (Center)**, and **Seconds (Right)**.
Each row represents a power of 2 (starting from the bottom):
* **Row 1 (Bottom):** 1
* **Row 2:** 2
* **Row 3:** 4
* **Row 4:** 8
* **Row 5 (Hours only):** 16

To get the value for each column, simply sum the values of the lit LEDs.

## Bill of Materials (BOM)
* **Microcontroller:** ESP32 (e.g., DevKit V1).
* **Display Drivers:** 3x 74HC595 Shift Registers.
* **LEDs:** 17x 5mm Blue LEDs.
* **Resistors:** 17x 220-330Ω resistors.
* **Real-Time Clock:** DS3231 RTC module.
* **Case:** 3D Printed in Matte Black PLA.

## Wiring Diagram
Connect the Shift Registers to the ESP32 as defined in the code:
* **DATA_PIN:** GPIO 13
* **LATCH_PIN:** GPIO 27
* **CLOCK_PIN:** GPIO 14

## License
This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
