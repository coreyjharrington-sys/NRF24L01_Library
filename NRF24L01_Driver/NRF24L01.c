/*
 * NRF24L01.c
 *
 *  Created on: Dec 15, 2025
 *      Author: cjh42
 */

#include "stm32l4xx_hal.h"
#include "NRF24L01.h"

//defining the SPI handler
extern SPI_HandleTypeDef hspi3;
#define NRF24_SPI &hspi3

//for NRF_CE on PB7, this is the nRF24 enable
#define NRF24_CE_PORT	GPIOB
#define NRF24_CE_PIN	GPIO_PIN_7

//for SPI3_ICS on PB6, this is the Chip Select pin in SPI
#define NRF24_CSN_PORT	GPIOB
#define NRF24_CSN_PIN	GPIO_PIN_6

//Function for selecting the NRF24, slave device
void CS_Select (void)
{
	HAL_GPIO_WritePin(NRF24_CSN_PORT, NRF24_CSN_PIN, GPIO_PIN_RESET);
}

//Function for de-selecting the NRF24, slave device
void CS_UnSelect (void)
{
	HAL_GPIO_WritePin(NRF24_CSN_PORT, NRF24_CSN_PIN, GPIO_PIN_SET);
}

//Function for activating the NRF24
void CE_Enable (void)
{
	HAL_GPIO_WritePin(NRF24_CE_PORT, NRF24_CE_PIN, GPIO_PIN_SET);//inverted
}

//Function for de-activating the NRF24
void CE_Disable (void)
{
	HAL_GPIO_WritePin(NRF24_CE_PORT, NRF24_CE_PIN, GPIO_PIN_RESET);//inverted
}

//Function to write data to a particular register
void nrf24_WriteReg (uint8_t Reg, int8_t Data)
{
	uint8_t buf[2]; //creates a buffer that holds 2 Bytes of data
	buf[0] = Reg|1<<5;	//0th Byte is the Register, put a 1 in the 5th postion
	buf[1] = Data;

	//Pull the CS Pin LOW to select the device
	CS_Select();

	//Transmitt the buffer
	HAL_SPI_Transmit(NRF24_SPI, buf, 2, 1000);

	//Pull CS high to release the device
	CS_UnSelect();

}

//function for sending multiple bytes starting from a particular register
void nrf24_WriteRegMulti (uint8_t Reg, uint8_t *data, int size)
{

	uint8_t buf[2]; //creates a buffer that holds 2 Bytes of data
	buf[0] = Reg|1<<5;	//0th Byte is the Register, put a 1 in the 5th postion
//	buf[1] = Data;

	//Pull the CS Pin LOW to select the device
	CS_Select();

	//Transmitt the buffer
	HAL_SPI_Transmit(NRF24_SPI, buf, 1, 100);
	HAL_SPI_Transmit(NRF24_SPI, data, size, 1000);

	//Pull CS high to release the device
	CS_UnSelect();

}

//Function for reading a single register
uint8_t nrf24_ReadReg (uint8_t Reg)
{
	uint8_t data = 0; //varible where you can store data
	//Pull the CS Pin LOW to select the device
	CS_Select();

	//Sends register selection
	HAL_SPI_Transmit(NRF24_SPI, &Reg, 1, 100);
	//Receives the value of that register
	HAL_SPI_Receive(NRF24_SPI, &data, 1, 100);

	//Pull CS high to release the device
	CS_UnSelect();

	return data;
}

// Function to read multiple bytes from the register
void nrf24_ReadReg_Multi (uint8_t Reg, uint8_t *data, int size)
{
	//Pull the CS Pin LOW to select the device
	CS_Select();

	//Sends register selection
	HAL_SPI_Transmit(NRF24_SPI, &Reg, 1, 100);
	//Receives the value of that register and the following registers up to size
	HAL_SPI_Receive(NRF24_SPI, data, size, 1000);

	//Pull CS high to release the device
	CS_UnSelect();

}

//function for sending a command to the NRF24
void nrf24_SendCmd (uint8_t cmd)
{
	//Pull the CS Pin LOW to select the device
	CS_Select();

	//Sends command
	HAL_SPI_Transmit(NRF24_SPI, &cmd, 1, 100);

	//Pull CS high to release the device
	CS_UnSelect();
}


// inital config, Common for TX and RX mode
void NRF24_Init (void)
{
	//disable the chip before config the device
	CE_Disable();

	nrf24_WriteReg(CONFIG, 0); //will be config later

	nrf24_WriteReg(EN_AA, 0); //No Auto ACK

	nrf24_WriteReg(EN_RXADDR, 0); //will be config later, no pipes enabled

	nrf24_WriteReg(SETUP_AW, 0x03); // 0x03 = 11, 5 Bytes for the TX and RX address

	nrf24_WriteReg(SETUP_RETR, 0); //Disabled because not using Auto ACK

	nrf24_WriteReg(RF_CH, 0); //Channel set up later

	nrf24_WriteReg(RF_SETUP, 0x0E); // 0000 1110 = 0x0E 0 LNA gain, Power 0dBm, data rate = 2MBps, no force PLL

	//Keep chip disabled after configuration, this is an extra check
	CE_Disable();

}

//Set up Tx mode
void NRF24_TxMode (uint8_t *Address, uint8_t channel)// argument takes pointer to the address
{

	//disable the chip before config the device
	CE_Disable();

	//Set channel
	nrf24_WriteReg(RF_CH, channel);

	//Set Tx Address
	nrf24_WriteRegMulti(TX_ADDR, Address, 5); //Writes 5 bytes of address to Tx_ADDR register

	//Set the Config register deterministically
	nrf24_WriteReg(CONFIG, 0x02); //PWR_UP=1, PRIM_RX=0

	//add 3ms delay to let config settle
	HAL_Delay(3);

	//enable after configuration
	CE_Disable();

}

//transmit the data
uint8_t NRF24_Transmit(uint8_t *data)
{
	//Create command varible
	uint8_t cmdtosend = 0;

	// Clear all IRQ flags: RX_DR, TX_DS, MAX_RT flags
	nrf24_WriteReg(STATUS, 0x70);

	//select device
	CS_Select();

	cmdtosend = W_TX_PAYLOAD; //set cmd to transmit TX Payload
	//Send the command to nRF24
	HAL_SPI_Transmit(NRF24_SPI, &cmdtosend, 1, 100);

	//Send the payload
	HAL_SPI_Transmit(NRF24_SPI, data, 32, 1000);

	//un-select device
	CS_UnSelect();

	CE_Enable();
	HAL_Delay(1);//delay of 1 ms
	CE_Disable();

// Checks the STATUS TS_DS which is asserted when packet Transmitted.
	uint8_t status = nrf24_ReadReg(STATUS);
	if (status & (1<<5)) // TX_DS
	{
	    nrf24_SendCmd(FLUSH_TX);
	    return 1;
	}
	return 0;
}

//Set up RX mode
void NRF24_RxMode (uint8_t *Address, uint8_t channel)
{
	//disable the chip before config the device
	CE_Disable();

	//Set channel
	nrf24_WriteReg(RF_CH, channel);

	//Set pipe 0 in the EN_RXADDR register
	nrf24_WriteReg (EN_RXADDR, 0x01);

	//Set Rx Address for data pipe 1
	nrf24_WriteRegMulti(RX_ADDR_P0, Address, 5); //Writes 5 bytes of address to Tx_ADDR register

	//Sets 32 bytes for payload data pipe 1
	nrf24_WriteReg (RX_PW_P0, 32);

	//Power up and Prim TX deterministically
	nrf24_WriteReg(CONFIG, 0x03); // PWR_UP=1, PRIM_RX=1

	//add 3ms delay to let config settle
	HAL_Delay(3);

	//enable after configuration
	CE_Enable();

}

uint8_t NRF24_RXDataAvailable (int pipenum)
{
    uint8_t status = nrf24_ReadReg(STATUS);

    if (status & (1<<6)) // Checks if RX_DR set
    {
        uint8_t pipe = (status >> 1) & 0x07; // extracts  bits 3:1, p
        if (pipe == pipenum)
        {
            nrf24_WriteReg(STATUS, (1<<6)); // clear RX_DR
            return 1;
        }
    }
    return 0;
}

void NRF24_Receive (uint8_t *data)
{
	//makes sure the radio stays listening
	CE_Enable();

	//Create command varible
	uint8_t cmdtosend = 0;

	//select device
	CS_Select();

	cmdtosend = R_RX_PAYLOAD; //set cmd to Receive TX Payload
	//Send the command to nRF24
	HAL_SPI_Transmit(NRF24_SPI, &cmdtosend, 1, 100);

	//Receive the payload
	HAL_SPI_Receive(NRF24_SPI, data, 32, 1000);

	//un-select device
	CS_UnSelect();

	// Clear RX_DR, TX_DS, MAX_RT
	nrf24_WriteReg(STATUS, 0x70);

//	cmdtosend = FLUSH_RX; //set cmd to flush RX fifo, this should probably be removed and put into an error recovery function at some point
//	nrf24_SendCmd(cmdtosend); //send cmd
}
