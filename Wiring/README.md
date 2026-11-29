# Wiring for Plantery and Glovery

Welcome to the wiring guides for both **Plantery** and **Glovery**. Here you'll be able to see the image and table for the pin connections as well as the Wago cable connections.

This document includes :

- [Plantery Wiring](#plantery-wiring)
    - [Plantery Wiring Table](#plantery-wiring-table)
    - [Wago Blocks for Plantery](#wago-blocks-for-plantery)
- [Glovery Wiring](#glovery-wiring)
    - [Glovery Wiring Table](#glovery-wiring-table)
    - [Wago Blocks for Glovery](#wago-blocks-for-glovery)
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
| XIAO D8       | TFT SCK, Touch T_CLK,                               | Wago  221-413                   |
| XIAO D9       | Touch T_DO                                          | ILI9341                         |
| XIAO D10      | TFT SDI, Touch T_DIN                                | Wago  221-413                   |
| XIAO 3V3      | 3V3 ILI9341 (TFT VCC, TFT LED), 3V3 Moisture Sensor | Wago  221-415                   |
| XIAO 5V       | DFPlayer Mini VCC                                   | DFPlayer Mini                   |
| XIAO GND      | All Sensors' GND     (DFMini, TFT, Soil)            | Wago  221-415                   |
| DFPlayer SPK1 | Speaker +                                           | Speaker                         |
| DFPlayer SPK2 | Speaker -                                           | Speaker                         |


#### Wago Blocks for Plantery

| Wago Type          | CONNECTION                                                                       |
| -------------      | ---------------------------------------------------                              |
| Wago  221-413      | TFT SCK, Touch T_CLK, XIAO D8                                                    |
| Wago  221-413      | TFT SDI, Touch T_DIN, XIAO D10                                                   |
| Wago  221-415      | XIAO 3V3, TFT VCC, TFT LED, Moisture Sensor VCC                    |
| Wago  221-415      | XIAO GND, TFT LCD GND, DFMini Player GND, Moisture Sensor GND                    |


---

## Glovery Wiring

<img src="img/glovery.png">

### Glovery Wiring Table


| PINS      | CONNECTION            | COMPONENT         |
| --------- | ----------------      | ------------      |
| XIAO D4   | MPU6050 and OLED SDA  | Wago 221-413      |
| XIAO D5   | MPU6050 and  OLED SCL | Wago 221-413      |
| XIAO 3V3  | All Sensors' 3V3      | Wago 221-413      |
| XIAO GND  | All Sensors' GND      | Wago 221-413      |
| XIAO BAT+ | LiPo Battery+         | LiPo Battery      |
| XIAO BAT- | LiPo Battery-         | LiPo Battery      |

#### Wago Blocks for Glovery

| Wago Type          | CONNECTION                                                                       |
| -------------      | ---------------------------------------------------                              |
| Wago  221-413      | MPU6050 SDA, OLED SDA, XIAO D4                                                   |
| Wago  221-413      | MPU6050 SCL, OLED SCL, XIAO D5                                                   |
| Wago  221-413      | MPU6050 VCC, OLED VCC, XIAO 3V3                                                   |
| Wago  221-413      | MPU6050 GND, OLED GND, XIAO GND                                                   |
