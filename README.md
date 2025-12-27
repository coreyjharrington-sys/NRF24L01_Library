# **STM32 + nRF24L01 Wireless Link**  
*A two‑node embedded system demonstrating register‑level RF communication, SPI protocol handling, and hardware‑validated debugging.*

---

## **Overview**

This project implements a complete **transmit/receive wireless link** between two STM32L4 microcontrollers using the **nRF24L01+ 2.4 GHz transceiver**.  
The goal was to build a **deterministic, register‑level driver** for the nRF24L01 — no libraries, no HAL wrappers — and validate every step using a **logic analyzer**.

The result is a clean, maintainable, and well‑documented embedded system suitable for:

- Demonstrating low‑level SPI communication  
- Understanding RF register configuration  
- Debugging real‑world timing and hardware behavior  
- Building a foundation for more advanced wireless protocols  

Both nodes (TX and RX) run on STM32L4 Nucleo boards and communicate over a shared 5‑byte address on a selectable RF channel.

---

## **Repository Structure**

```
nrf24-stm32-demo/
│
├── tx-node/
│   ├── Core/
│   ├── Drivers/
│   ├── Src/
│   ├── Inc/
│   └── main.c
│
├── rx-node/
│   ├── Core/
│   ├── Drivers/
│   ├── Src/
│   ├── Inc/
│   └── main.c
│
├── nrf24-driver/
│   ├── NRF24L01.c
│   ├── NRF24L01.h
│
└── README.md
```
---

## **Hardware Setup**

### **Components**
- 2× STM32L4 Nucleo boards  
- 2× nRF24L01+ modules  
- Breadboards and jumper wires  
- Logic analyzer (Saleae‑compatible)  
- UART‑to‑USB for debugging  

### **Wiring (per node)**

| nRF24L01 Pin | STM32 Pin | Notes |
|--------------|-----------|-------|
| VCC          | 3.3 V     | Must be stable; add 10 µF + 100 nF decoupling |
| GND          | GND       | Shared ground required |
| CE           | PB7       | Radio enable |
| CSN          | PB6       | SPI chip select |
| SCK          | SPI3_SCK  | Mode 0 |
| MOSI         | SPI3_MOSI | 8‑bit |
| MISO         | SPI3_MISO | 8‑bit |
| IRQ          | (optional) | Not used in this version |

### **Breadboard Photos**

![Tx Node Prototyping](Pictures/TxNode.jpg)
Tx Node Prototyping
![Rx Node Prototyping](Pictures/RxNode.jpg)
Rx Node Prototyping
---

## **Software Architecture**

### **Driver Goals**
- Deterministic register writes  
- No hidden state  
- Datasheet‑accurate timing  
- Clean, readable function names  
- Symmetric TX/RX configuration paths  

### **Key Driver Functions**

#### Initialization
```c
void NRF24_Init(void);
```

#### Mode Configuration
```c
void NRF24_TxMode(uint8_t *Address, uint8_t channel);
void NRF24_RxMode(uint8_t *Address, uint8_t channel);
```

#### Data Transfer
```c
uint8_t NRF24_Transmit(uint8_t *data);
uint8_t NRF24_RXDataAvailable(int pipenum);
void NRF24_Receive(uint8_t *data);
```

#### Low‑Level SPI Helpers
```c
void nrf24_WriteReg(uint8_t reg, int8_t data);
void nrf24_WriteRegMulti(uint8_t reg, uint8_t *data, int size);
uint8_t nrf24_ReadReg(uint8_t reg);
void nrf24_ReadReg_Multi(uint8_t reg, uint8_t *data, int size);
void nrf24_SendCmd(uint8_t cmd);
```

---

## **RF Configuration**

### **Addressing**
Both nodes share a 5‑byte address:
```
EE DD CC BB AA
```

### **Channel**
Channel is selectable; this demo uses:
```
RF_CH = 80  (2.480 GHz)
```

### **Payload**
- Fixed 32‑byte payloads  
- Zero‑padded strings (e.g., “Hello World”)  

### **Auto‑ACK**
Disabled for simplicity:
```
EN_AA = 0
SETUP_RETR = 0
```

---

## **SPI Analysis**

This project includes logic analyzer captures showing:

- STATUS register reads (`0x07`)  
- TX payload writes (`0xA0`)  
- RX payload reads (`0x61`)  
- (Future) IRQ flag clearing (`0x27 0x70`)  
- CE pulse timing during TX  
- RX_DR behavior during packet reception  

![SPIofTransmit](Pictures/PayloadTx.png)
A capture of SPI exchange between MCU and NRF24L01 when transmitting payload
![SPIofReceive](Pictures/ReceiveCapture.jpg)
A capture of SPI exchange between MCU and NRF24L01 Receiving payload

### **Example Timing Diagram**
*(ToBeAdded)*

---

## **UART Output**

The RX node sends received payloads over UART:

```
Hello World
Hello World
Hello World
...
```
Currently this is done with the Logic Analyzer
![UARTofMessage](Pictures/RFHelloWorld.jpg)
A Capture of the message sent by the receving node via UART

---

## **Lessons Learned**

### **1. CE and CSN timing must be deterministic**
- CE must remain low during configuration  
- CE pulse width during TX must exceed 10 µs  
- CSN must toggle cleanly around every SPI frame  

### **2. STATUS register behavior is key to debugging**
Understanding bits 6:0 (RX_DR, TX_DS, MAX_RT, RX_P_NO) made it possible to diagnose:

- Missed packets  
- FIFO state  
- Timing issues  
- Radio resets  

### **3. Logic analyzer is indispensable**
Every bug in this project was solved by:

- Capturing SPI frames  
- Comparing them to the datasheet  
- Verifying timing against CE/SCK edges  

---

## **Future Improvements**

- **Dynamic payload length (DPL)**  
  More efficient transmissions and variable‑length messages.

- **Auto‑ACK + retransmit**  
  Reliable link layer with automatic retries.

- **Interrupt‑driven RX**  
  Replace polling with IRQ‑based packet handling.

- **Multi‑pipe RX**  
  Support multiple transmitters on different pipes.

- **CRC configuration**  
  Enable 1‑ or 2‑byte CRC for robustness.

- **Higher‑level protocol**  
  Add framing, sequence numbers, and application‑layer messages.

---

## **License**
This project is released under the BSD 3‑Clause License (matching STM32 HAL licensing).

---

## **Author**
**Corey H.**  
Embedded Systems Engineer  
Focused on register‑level protocols, SPI analysis, and hardware‑validated debugging.

---
