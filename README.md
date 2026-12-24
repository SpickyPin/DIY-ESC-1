# DIY-ESC-1
DIY Electronic Speed Controller (ESC) for a singular motor

Power Input:
    - 3-4S battery, or 11.1-14.8 nomial voltage
    - 20A continuous current, 30A peak current (based on the components selected)


Component Selection:
    - STM32F051K8 Microcontroller
        - Choosen for educational purposes, learning STM32 IDE and HAL coding, using high speed coding and signals

    - DRV8320RSRHAR Gate Driver IC
        - Choosen for compact design, internal safety features, internal buck converter for high efficiency +3V3 voltage

    - BSC032N04LS MOSFET
        - Choosen for high current capabilities, high switching frequencies, low drain-to-source resistance


PCB Design:
    - Compact Design
        - Reduce overall manufacturing costs and give an extra challenge

    - 4 Layer Board
        - Wanted consistent ground and more room for signal placement, found it was necessary for the initial design

    - Component placement
        - Have passive components be in an aesthetic order whilst maintaing efficiency and functionality