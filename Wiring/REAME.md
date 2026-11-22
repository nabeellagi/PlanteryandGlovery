# Wiring for Plantery and Glovery

Welcome to the wiring guides for both **Plantery** and **Glovery**. Here you'll be able to see the image and table for the pin connections as well as the Wago cable connections.

This document includes :

- [Plantery Wiring](#plantery-wiring)
    - [Plantery Wiring Table](#plantery-wiring-table)
- [Glovery Wiring](#glovery-wiring)
    - [Glovery Wiring Table](#glovery-wiring-table)

---

## Plantery Wiring

<img src="img/plantery.png">

### Plantery Wiring Table

| PINS          | CONNECTION                                          | COMPONENT                       |
| ------------- | --------------------------------------------------- | ------------------------------- |
| XIAO D0       | Soil AOUT                                           | CAPACITIVE MOISTURE SENSOR v1.2 |
| XIAO D1       | TFT CS                                              | ILI9341                         |
| XIAO D2       | TFT D/C                                             | ILI9341                         |
| XIAO D3       | Touch T_CS                                          | ILI9341                         |
| XIAO D4       | TFT RST                                             | ILI9341                         |
| XIAO D5       | BUSY                                                | DFPlayer Mini                   |
| XIAO D6       | RX                                                  | DFPlayer Mini                   |
| XIAO D7       | TX                                                  | DFPlayer Mini                   |
| XIAO D8       | TFT SCK, Touch T_CLK,                               | Wago                            |
| XIAO D9       | Touch T_DO                                          | ILI9341                         |
| XIAO D10      | TFT SDI, Touch T_DIN                                | ILI9341                         |
| XIAO 3V3      | 3V3 ILI9341 (TFT VCC, TFT LED), 3V3 Moisture Sensor | Wago                            |
| XIAO 5V       | DFPlayer Mini VCC                                   | DFPlayer Mini                   |
| XIAO GND      | All Sensors' GND                                    | Wago                            |
| DFPlayer SPK1 | Speaker +                                           | Speaker                         |
| DFPlayer SPK2 | Speaker -                                           | Speaker                         |

---

## Glovery Wiring

<img src="img/glovery.png">


| PINS      | CONNECTION       | COMPONENT    |
| --------- | ---------------- | ------------ |
| XIAO D2   | OLED SDA         | OLED         |
| XIAO D3   | OLED SCK         | OLED         |
| XIAO D4   | MPU6050 SDA      | MPU6050      |
| XIAO D5   | MPU6050 SCL      | MPU6050      |
| XIAO 3V3  | All Sensors' 3V3 | Wago         |
| XIAO GND  | All Sensors' GND | Wago         |
| XIAO BAT+ | LiPo Battery+    | LiPo Battery |
| XIAO BAT- | LiPo Battery-    | LiPo Battery |