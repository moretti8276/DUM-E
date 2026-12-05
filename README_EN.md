<div align="center">

# DUM-E

**Educational robotic arm for color-based sorting**

![Raspberry Pi Pico](https://img.shields.io/badge/Raspberry_Pi_Pico-RP2040-7138AA)
![Interface](https://img.shields.io/badge/Interface-Web_Serial-008B9A)
![Assembly](https://img.shields.io/badge/Assembly-STEP-7138AA)

[Leia em português](README.md)

<img src="assets/prototipo.jpeg" alt="DUM-E prototype with its vacuum cup and trays for colored parts" width="440">

</div>

## From sensor to tray

DUM-E is a capstone project by Industrial Automation students at Etec Prof.ª Ilza Nascimento Pintus in São José dos Campos, Brazil. The prototype combines a 3D-printed structure, color sensing, and vacuum gripping to sort red, green, and blue PLA parts.

1. Place a part at the reading station. The **TCS34725** measures red, green, blue, and clear channels.
2. The **Raspberry Pi Pico** sends the readings to the computer over USB. The **V10 dashboard** classifies the color using calibration references and selects the destination.
3. The Pico drives four servos through the **PCA9685** and controls the pump and valve. The vacuum cup picks up the part, the arm deposits it in the corresponding color bin, and the arm returns to its configured position.

## Project files

| Folder | Contents |
| --- | --- |
| [Firmware](firmware/) | Original Arduino sketch from December 4, 2026, and build instructions |
| [Dashboard](dashboard/) | Original V10 HTML dashboard and connection instructions |
| [CAD](CAD/) | STEP assembly supplied by the team |
| [Hardware](hardware/) | Supplied wiring diagram showing five servos |
| [Documentation](documentation/) | [Paper with email addresses removed](documentation/TCC-DUM-E.pdf) and [revision comparison](documentation/REVISOES.md) |
| [Gallery](assets/) | Prototype photo and CAD views |

## Assembly and operation

Open the [STEP file](CAD/projeto_de_montagem.step.zip) in your CAD software to explore the assembly. Consult the [revision comparison](documentation/REVISOES.md) for differences in servo channels, relay contacts, and sensor lighting before using the supplied diagram as a wiring reference.

Build the [firmware](firmware/) for the Pico and open the [dashboard](dashboard/DUM-E_Dashboard_V10.html) in Chrome or Edge. Connect the Pico using a USB data cable. Calibrate the empty station and the three colors, teach the positions, and verify movements manually before running an automatic route. Keep the computer connected during sorting.

| Reading station view | Sorting bins view |
| --- | --- |
| ![CAD view 1](assets/cad_vista_01.jpeg) | ![CAD view 2](assets/cad_vista_02.jpeg) |

## Team

Felipe Batista Moretti de Oliveira · Gabriel Paulo Ramos de Oliveira · João Ricardo Fidelis dos Santos · Kenedy Sales dos Santos · Yago Xavier Bueno dos Reis

**Advisor** · Simone Aparecida Alves Pinto

Extract the CAD ZIP to open the STEP file in your modeling software.
