/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    subghz_phy_app.c
  * @author  MCD Application Team
  * @brief   Application of the SubGHz_Phy Middleware
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "platform.h"
#include "sys_app.h"
#include "subghz_phy_app.h"
#include "radio.h"

/* USER CODE BEGIN Includes */
#include "stm32_timer.h"
#include "app_version.h"
#include "stm32_seq.h"
#include "utilities_def.h"
#include "subghz_phy_version.h"
#include "usart.h"
#include <string.h>
/* USER CODE END Includes */

/* External variables ---------------------------------------------------------*/
/* USER CODE BEGIN EV */

/* USER CODE END EV */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/*
 * Estados enum para el transmisor
 */

typedef enum
{
  RX_UART,
  TX_LORA,
  TX_LORA_DONE,
  TX_LORA_TIMEOUT,
} States_t;

/*
 * Estados para el receptor
 */
/*
typedef enum
{
  RX_LORA,
  RX_LORA_DONE,
  RX_LORA_TIMEOUT,
  RX_LORA_ERROR,
  TX_UART_DONE,
} States_t;
*/
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* Configurations */
/*Timeout*/
#define RX_TIMEOUT_VALUE              3000
#define TX_TIMEOUT_VALUE              3000
/* PING string*/
//#define PING "PING"
/* PONG string*/
//#define PONG "PONG"
/*Size of the payload to be sent*/
/* Size must be greater of equal the PING and PONG*/
#define MAX_APP_BUFFER_SIZE          255
#if (PAYLOAD_LEN > MAX_APP_BUFFER_SIZE)
#error PAYLOAD_LEN must be less or equal than MAX_APP_BUFFER_SIZE
#endif /* (PAYLOAD_LEN > MAX_APP_BUFFER_SIZE) */

#define UART_RX_SIZE        16
#define LED_PERIOD_MS                 200
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* Radio events function pointer */
static RadioEvents_t RadioEvents;

/* USER CODE BEGIN PV */
/*
 * codigo para Transmisor
 */

static States_t State=RX_UART;

static uint8_t BufferTx[MAX_APP_BUFFER_SIZE];
static uint8_t dataRX[UART_RX_SIZE];

// ------Para el receptor

/*
 static States_t State=RX_LORA;

static uint8_t BufferRx[MAX_APP_BUFFER_SIZE];
static uint16_t RxBufferSize = 0;
static int8_t RssiValue = 0;
static int8_t SnrValue = 0;

*/
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/*!
 * @brief Function to be executed on Radio Tx Done event
 */
static void OnTxDone(void);

/**
  * @brief Function to be executed on Radio Rx Done event
  * @param  payload ptr of buffer received
  * @param  size buffer size
  * @param  rssi
  * @param  LoraSnr_FskCfo
  */
static void OnRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t LoraSnr_FskCfo);

/**
  * @brief Function executed on Radio Tx Timeout event
  */
static void OnTxTimeout(void);

/**
  * @brief Function executed on Radio Rx Timeout event
  */
static void OnRxTimeout(void);

/**
  * @brief Function executed on Radio Rx Error event
  */
static void OnRxError(void);

/* USER CODE BEGIN PFP */
//static void EnciendeLed(void);

static void ProccesAP(void);


/* USER CODE END PFP */

/* Exported functions ---------------------------------------------------------*/
void SubghzApp_Init(void)
{
  /* USER CODE BEGIN SubghzApp_Init_1 */
	 APP_LOG(TS_OFF, VLEVEL_M, "\n\rPING PONG\n\r");
	  /* Get SubGHY_Phy APP version*/
	  APP_LOG(TS_OFF, VLEVEL_M, "APPLICATION_VERSION: V%X.%X.%X\r\n",
	          (uint8_t)(APP_VERSION_MAIN),
	          (uint8_t)(APP_VERSION_SUB1),
	          (uint8_t)(APP_VERSION_SUB2));

	  /* Get MW SubGhz_Phy info */
	  APP_LOG(TS_OFF, VLEVEL_M, "MW_RADIO_VERSION:    V%X.%X.%X\r\n",
	          (uint8_t)(SUBGHZ_PHY_VERSION_MAIN),
	          (uint8_t)(SUBGHZ_PHY_VERSION_SUB1),
	          (uint8_t)(SUBGHZ_PHY_VERSION_SUB2));

  /* USER CODE END SubghzApp_Init_1 */

  /* Radio initialization */
  RadioEvents.TxDone = OnTxDone;
  RadioEvents.RxDone = OnRxDone;
  RadioEvents.TxTimeout = OnTxTimeout;
  RadioEvents.RxTimeout = OnRxTimeout;
  RadioEvents.RxError = OnRxError;

  Radio.Init(&RadioEvents);

  /* USER CODE BEGIN SubghzApp_Init_2 */

  // Configuracion de la frecuencia del canal
  Radio.SetChannel(RF_FREQUENCY);

  APP_LOG(TS_ON,VLEVEL_L,"-----------\n\r");
    APP_LOG(TS_ON,VLEVEL_L,"MODULACION LORA\n\r");
    APP_LOG(TS_ON,VLEVEL_L,"LORA_BW=%d kHz\n\r",(1<<LORA_BANDWIDTH)*125);
    APP_LOG(TS_ON,VLEVEL_L,"LORA_SF=%d\n\r",LORA_SPREADING_FACTOR);

    Radio.SetTxConfig(MODEM_LORA,TX_OUTPUT_POWER,0,LORA_BANDWIDTH,
  		  	  	  LORA_SPREADING_FACTOR,LORA_CODINGRATE,
  				  LORA_PREAMBLE_LENGTH,LORA_FIX_LENGTH_PAYLOAD_ON,
  				  true,0,0,LORA_IQ_INVERSION_ON,TX_TIMEOUT_VALUE);
    Radio.SetRxConfig(MODEM_LORA,LORA_BANDWIDTH,LORA_SPREADING_FACTOR
  		  	  	  	,LORA_CODINGRATE,0,LORA_PREAMBLE_LENGTH,LORA_SYMBOL_TIMEOUT,
  					LORA_FIX_LENGTH_PAYLOAD_ON,0,true,0,0,LORA_IQ_INVERSION_ON,true);

    Radio.SetMaxPayloadLength(MODEM_LORA, MAX_APP_BUFFER_SIZE);
    UTIL_SEQ_RegTask((1 << CFG_SEQ_Task_SubGHz_Phy_App_Process), UTIL_SEQ_RFU, ProccesAP);

	  MX_USART2_UART_Init();
    memset(dataRX,0,UART_RX_SIZE);
    HAL_UART_Receive_DMA(&huart2, dataRX, UART_RX_SIZE);
    /*
    State = RX_LORA;
    Radio.Rx(RX_TIMEOUT_VALUE);
*/
  /* USER CODE END SubghzApp_Init_2 */
}

/* USER CODE BEGIN EF */

/* USER CODE END EF */

/* Private functions ---------------------------------------------------------*/
static void OnTxDone(void)
{
  /* USER CODE BEGIN OnTxDone */

	// ---PARA TRANSMISOR
APP_LOG(TS_ON,VLEVEL_L,"LoRa Tx Done\n\r");
	State= TX_LORA_DONE;
	UTIL_SEQ_SetTask((1 << CFG_SEQ_Task_SubGHz_Phy_App_Process), CFG_SEQ_Prio_0);


  /* USER CODE END OnTxDone */
}

static void OnRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t LoraSnr_FskCfo)
{
  /* USER CODE BEGIN OnRxDone */
	/*
	 APP_LOG(TS_ON, VLEVEL_L, "LoRa Rx Done\n\r");
	  APP_LOG(TS_ON, VLEVEL_L, "RSSI=%d dBm, SNR=%d dB\n\r", rssi, LoraSnr_FskCfo);

	  Radio.Sleep();

	  memset(BufferRx, 0, MAX_APP_BUFFER_SIZE);

	  if (size <= MAX_APP_BUFFER_SIZE)
	  {
	    RxBufferSize = size;
	  }
	  else
	  {
	    RxBufferSize = MAX_APP_BUFFER_SIZE;
	  }

	  memcpy(BufferRx, payload, RxBufferSize);

	  RssiValue = rssi;
	  SnrValue = LoraSnr_FskCfo;

	  State = RX_LORA_DONE;
	  UTIL_SEQ_SetTask((1 << CFG_SEQ_Task_SubGHz_Phy_App_Process), CFG_SEQ_Prio_0);
	  */
  /* USER CODE END OnRxDone */
}

static void OnTxTimeout(void)
{
  /* USER CODE BEGIN OnTxTimeout */

	APP_LOG(TS_ON, VLEVEL_L, "OnTxTimeout\n\r");

		  State = TX_LORA_TIMEOUT;
		  UTIL_SEQ_SetTask((1 << CFG_SEQ_Task_SubGHz_Phy_App_Process), CFG_SEQ_Prio_0);

  /* USER CODE END OnTxTimeout */
}

static void OnRxTimeout(void)
{
  /* USER CODE BEGIN OnRxTimeout */

 /*
	APP_LOG(TS_ON, VLEVEL_L, "OnRxTimeout\n\r");
		  State = RX_LORA_TIMEOUT;

		  UTIL_SEQ_SetTask((1 << CFG_SEQ_Task_SubGHz_Phy_App_Process), CFG_SEQ_Prio_0);
*/

  /* USER CODE END OnRxTimeout */
}

static void OnRxError(void)
{
  /* USER CODE BEGIN OnRxError */

	/*
	 APP_LOG(TS_ON, VLEVEL_L, "LoRa Rx Error\n\r");

	  State = RX_LORA_ERROR;
	  UTIL_SEQ_SetTask((1 << CFG_SEQ_Task_SubGHz_Phy_App_Process), CFG_SEQ_Prio_0);

	*/
  /* USER CODE END OnRxError */
}

/* USER CODE BEGIN PrFD */

void UART_Rx_Event(void)
{
    State = TX_LORA;

    UTIL_SEQ_SetTask(
        (1 << CFG_SEQ_Task_SubGHz_Phy_App_Process),
        CFG_SEQ_Prio_0);
}

/*
void UART_Tx_Event(void)
{

	  {
	    State = TX_UART_DONE;
	    UTIL_SEQ_SetTask((1 << CFG_SEQ_Task_SubGHz_Phy_App_Process), CFG_SEQ_Prio_0);
	  }
}
*/
static void ProccesAP(void){

	switch (State)
	  {
	    case TX_LORA:
	      APP_LOG(TS_ON, VLEVEL_L, "Enviando UART por LoRa\n\r");

	      Radio.Sleep();

	      memset(BufferTx, 0, MAX_APP_BUFFER_SIZE);
	      memcpy(BufferTx, dataRX, UART_RX_SIZE);

	      Radio.Send(BufferTx, UART_RX_SIZE);
	      break;

	    case TX_LORA_DONE:
	    case TX_LORA_TIMEOUT:
	      APP_LOG(TS_ON, VLEVEL_L, "Esperando nuevo dato UART\n\r");

	      memset(dataRX, 0, UART_RX_SIZE);
	      State = RX_UART;
	      HAL_UART_Receive_DMA(&huart2, dataRX, UART_RX_SIZE);
	      break;

	    case RX_UART:
	    default:
	      break;
	  }

}

/*static void EnciendeLed(void){
	HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
	//UTIL_TIMER_Start(&timerLed);
}*/
/* USER CODE END PrFD */
