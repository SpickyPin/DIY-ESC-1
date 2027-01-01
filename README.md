# DIY-ESC-1

ONGOING AS OF LATEST COMMIT

DIY Electronic Speed Controller (ESC) for a singular motor

Hey, this is my first major Embedded project. This project is a singular Electronic Speed Controller (ESC) for a three phase Brushless Motor (BLDC motor). I wanted to challenge myself in both hardware and software elements of a project, where I wanted to system to use a STM32 rather than an arduino which I was used to in other minor projects beforehand, additionally, I also had the criteria of trying to make the PCB as small as possible, landing on an area of 40mm x 30mm (excluding solder pads).

To challenge myself further, I decided to use pure register level code in C throughout the firmware portion of this project, allowing me to develop a higher understanding of the hardware within the STM32 and overall microcontrollers/processers. I also utilised the DRV320x gate drivers SPI communication to teach myself on how to use SPI myself, this being my first time using it.

Below is the documents & datasheets I used in both the firmware and hardware of this project:
 - Reference manual is essential for understanding firmware

    - STM32F051K8Ux data sheet:
    https://www.st.com/resource/en/datasheet/stm32f051c4.pdf

    - DRV832x data sheet:
    https://www.ti.com/lit/ds/symlink/drv8320r.pdf

    - STM32F0x1 reference manual:
    https://www.st.com/resource/en/reference_manual/DM00031936.pdf


ESC Specifications:

    - Board size: 40mm x 30mm
    - Board size w/ solder pads: 45mm x 35mm
    - Target battery compatibility: 3–4S LiPo.
    - Nominal input voltage: 11.1–14.8 V.
    - Maximum fully charged battery voltage: 16.8 V.
    - Logic voltage: 3.3 V.
    - Continuous current: 20A
    - MOSFET max on-resistance: 3.2mΩ