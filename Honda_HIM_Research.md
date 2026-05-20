# Research: DIY Honda HIM Tool & Protocol Reverse Engineering

## 1. Introduction
The Honda Interface Module (HIM) is a hardware device used as a bridge between a PC running the Honda Diagnostic System (HDS) and a Honda vehicle's OBD-II diagnostic port. It handles the low-level, real-time signaling required for vehicle networks, particularly K-Line (ISO 9141-2, KWP2000) and CAN (ISO 15765-4).

## 2. Hardware Architecture of a HIM
A typical DIY HIM requires the following hardware components:
- **Microcontroller (MCU):** An STM32, ESP32, or similar MCU to manage time-critical protocols (e.g., 5-baud initialization for K-Line) and buffer data.
- **USB-to-Serial Bridge:** FTDI (e.g., FT232RL) or CP2102 to provide a virtual COM port to the PC.
- **K-Line Transceiver:** ICs like L9637D or MC33660 to shift the 3.3V/5V MCU logic levels to the 12V K-Line vehicle logic, complete with fault protection.
- **CAN Transceiver:** ICs like TJA1050, SN65HVD230, or MCP2551 for 2008+ vehicles.
- **Power Supply:** A ruggedized step-down converter (buck converter) handling up to 40V automotive load dumps to step 12V from the OBD-II port down to 5V/3.3V.

## 3. Communication Protocols Involved

There are two distinct layers of communication happening:
1. **Vehicle Protocol (HIM <-> Vehicle):** K-Line (10400 baud, 8N1) and CAN bus (500 kbps). These are relatively well understood. For example, Honda's K-Line uses a Fast Init (pulling the K-Line low for 70ms, high for 130ms, then sending a `0xFE` KWP2000 initialization byte).
2. **PC Protocol (HDS <-> HIM):** This is a proprietary, undocumented serial protocol over RS-232/Virtual COM port. HDS sends command packets, and the HIM executes them on the vehicle bus.

## 4. Reverse Engineering the HDS-to-HIM Serial Protocol

To build a true "clone" of the HIM (where HDS thinks it is talking to an original HIM), this serial protocol must be reverse-engineered.

### Methodology for Reverse Engineering:
1. **Serial Sniffing (Man-in-the-Middle):**
   Use a software COM port sniffer (like Free Serial Port Monitor, Eltima, or a custom Python script using `pyserial` and `com0com` virtual ports) on the Windows machine running HDS.
2. **Packet Analysis:**
   Capture the serial data streams while performing actions in HDS (e.g., Connect, Read DTC, Clear DTC).
   - Identify the Wake-up / Handshake sequence.
   - Look for standard packet structures: `[Header/Sync] [Length] [Command ID] [Payload] [Checksum]`.
   - Correlate payloads with known vehicle diagnostic payloads (e.g., if you know a standard OBD2 RPM request is `01 0C`, look for that hex sequence wrapped inside the serial packet).

### Custom Tooling needed:
A Python-based Serial Proxy is the first step. It would create a virtual COM port `COM2`, connect to the physical HIM on `COM1`, and forward data bidirectionally while logging it in hex format to a file for analysis.

## 5. The Modern Alternative: J2534 Pass-Thru

Instead of reverse-engineering the legacy HIM protocol, modern Honda software (i-HDS) supports the **SAE J2534** standard.
- **What it is:** J2534 is a standardized API (a Windows DLL) that diagnostic software uses to talk to a VCI.
- **Why it's better:** We don't need to reverse-engineer HDS's proprietary serial protocol. We just write a C/C++ DLL implementing standard functions like `PassThruConnect`, `PassThruReadMsgs`, and `PassThruWriteMsgs`.
- **How to DIY:** The J2534 DLL communicates via USB to the DIY microcontroller using a simple, open protocol (like SLIP over UART). The MCU then executes the CAN/K-Line commands.

## 6. Execution Plan
To "start doing it", we will develop the foundational software tooling required for both reverse engineering and eventual device implementation.

**Step 1:** Create a Python Serial Sniffer/Proxy tool. This is essential if you want to reverse-engineer the proprietary HDS <-> HIM protocol.
**Step 2:** Create a C++ Skeleton for a J2534 Pass-Thru DLL. This provides the framework for the standardized, modern approach to interfacing with Honda i-HDS.
**Step 3:** Create an Arduino/ESP32 firmware skeleton to act as the hardware bridge, handling K-Line init based on known HondaECU open-source implementations.

## 7. Cheap & DIY Hardware Alternatives

If you do not want to build from absolute scratch using bare ICs on a breadboard, there are several extremely cheap or open-source hardware options available that support K-Line and CAN bus, suitable for a DIY J2534 or HIM project.

### 1. Mini VCI (J2534) cable (The ~$15 Option)
- **What it is:** A cheap Chinese clone cable originally meant for Toyota Techstream.
- **Hardware inside:** Most clones use an FTDI FT232RQ chip for USB and an STM32F103 (or cheaper clone like CH340 + Atmega) handling CAN/K-Line.
- **Why it's relevant:** It *already is* a J2534 device, and many people have successfully used it with Honda HDS/i-HDS with modified registry settings or drivers.
- **The "DIY" angle:** If the stock driver fails you for Honda flashing, you can physically open the cable, solder wires to the STM32's SWD programming pads, wipe the chip, and flash your own custom J2534 firmware onto it (search GitHub for "OpenJ2534" or "stm32 j2534"). It is the cheapest hardware platform available.

### 2. Tactrix OpenPort 2.0 Clones (~$25)
- **What it is:** Clones of the popular Subaru/Evo tuning tool.
- **Hardware inside:** High-speed ARM processor (NXP LPC2364 in original, various clones).
- **Pros:** Vastly superior hardware to the Mini VCI. It supports CAN and K-Line simultaneously and has much better voltage handling. It is natively a J2534 interface and works well with Honda HDS out of the box.

### 3. ESP32 + Macchina "SuperB" or Custom Shields
Since the Macchina M2 (Arduino Due based) is out of stock, the modern open-source alternative revolves around the ESP32.
- **The Setup:** Buy a cheap ESP32 DevKit ($4). Buy an SN65HVD230 CAN transceiver board ($2). Buy an L9637D or MC33660 K-line transceiver breakout. Wire them on a protoboard. Total cost: <$10.
- **Macchina SuperB / A0:** Look at the Macchina A0 (ESP32-based) or OBD2 breakout boards. Even if the M2 is gone, the ESP32 ecosystem has fully taken over.
- **Firmware:** You can run "Meatpi WiCAN" or similar open-source firmware on the ESP32 to act as a wireless J2534 device over WiFi.

### 4. Arduino + Freematics OBD-II Adapter
- Freematics makes various OBD-II Arduino adapters. While slightly more expensive (~$40-50), they are fully open-source hardware and software. They provide C++ libraries for K-Line and CAN initialization that you can easily adapt to act like a Honda HIM.

### Conclusion on Hardware:
The fastest, cheapest route to "DIY" this is to buy a **Mini VCI cable**, pop the plastic shell open, hook a $3 ST-Link V2 programmer to it, and flash an open-source J2534 firmware (like `jakka351/OpenJ2534`) adapted for Honda timings. If you want to wire it yourself, an **ESP32 with breakout boards** is the modern replacement for the Macchina M2.
