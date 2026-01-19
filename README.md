# Smart Binary Clock (ESP32)

A sleek, 3D-printed binary clock that synchronizes time via Wi-Fi (NTP) and features an RTC backup for precision.

![Binary Clock](https://github.com/yossiRav/Smart-Binary-Clock/blob/main/clock_image.jpg?raw=true)

## Features
* **Automatic Time Sync:** Connects to NTP servers to fetch accurate time.
* **Hardware RTC Backup:** Integrated DS3231 support to maintain time during power outages.
* **Professional Enclosure:** Custom-designed matte black case, optimized for the Bambu Lab A1 printer.
* **Educational Value:** A practical demonstration of binary (base-2) logic and ESP32 programming.

## Bill of Materials (BOM)
* **Microcontroller:** ESP32.
* **Display:** 17x Blue LEDs driven by 3x 74HC595 Shift Registers.
* **Real-Time Clock:** DS3231 RTC module.
* **Power:** 5V via USB-C/Micro-USB.

## How to Read
The LEDs are organized into three vertical columns: **Hours (Left)**, **Minutes (Center)**, and **Seconds (Right)**.
Each row represents a power of 2:
* **Bottom:** 1
* **Row 2:** 2
* **Row 3:** 4
* **Row 4:** 8
* **Top (Hours only):** 16

## License
This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
