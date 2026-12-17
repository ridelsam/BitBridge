/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "lwip/init.h"
#include "lwip/netif.h"
#include "lwip/ip4_addr.h"
#include "lwip/etharp.h"
#include "netif/ethernet.h"

/* Private variables ---------------------------------------------------------*/
static UART_HandleTypeDef huart3 = {0};

static uint8_t MAC_Addr[6] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01};
static ETH_HandleTypeDef heth = {0};

//ethernet FRAME buffers and descriptors
static ETH_DMADescTypeDef  rx_descriptors[ETH_RXBUFNB] __ALIGN_END = {0}; /* Ethernet Rx DMA Descriptors */
static ETH_DMADescTypeDef  tx_descriptors[ETH_TXBUFNB] __ALIGN_END = {0}; /* Ethernet Tx DMA Descriptors */
static uint8_t rx_buffer[ETH_RXBUFNB][ETH_RX_BUF_SIZE] __ALIGN_END = {0}; /* Ethernet Receive Buffers */
static uint8_t tx_buffer[ETH_TXBUFNB][ETH_TX_BUF_SIZE] __ALIGN_END = {0}; /* Ethernet Transmit Buffers */

static uint32_t phy_id1 = 0;
static uint32_t phy_id2 = 0;

static struct netif gnetif = {0}; /* network interface structure */


/* Function prototypes -------------------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_ETH_Init(void);
static void Ethernet_Poll(void);
static err_t ethernetif_init(struct netif *netif);
static err_t low_level_output(struct netif *netif, struct pbuf *p);


/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* MCU Configuration--------------------------------------------------------*/
  /*ethernet variables*/
  ip4_addr_t ipaddr = {0};
  ip4_addr_t netmask = {0};
  ip4_addr_t gateway = {0};

  /*uart variables*/
  //tx message
  uint8_t data_tx[] = "U\r\n";
  //rx message
  uint8_t data_rx[1] = {0};


  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* Configure the system clock */
  SystemClock_Config();

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART3_UART_Init();
  MX_ETH_Init();
  lwip_init();

  if (netif_add(&gnetif, &ipaddr, &netmask, &gateway, NULL, ethernetif_init, ethernet_input) == NULL)
  {
    Error_Handler();
  }
  
  if (HAL_UART_Transmit(&huart3, data_tx, sizeof(data_tx) - 1U, 100U) != HAL_OK)
  {
    Error_Handler();
  }
 

  HAL_GPIO_WritePin(LD1_GPIO_Port, LD1_Pin, GPIO_PIN_SET);

  /* Infinite loop */
  while (1)
  {
    Ethernet_Poll();

    HAL_StatusTypeDef status_rx;
    status_rx = HAL_UART_Receive(&huart3, data_rx, 1U, 100U);
    if (status_rx == HAL_OK)
    {
      if (HAL_UART_Transmit(&huart3, data_rx, 1U, 100U) != HAL_OK)
      {
        Error_Handler();
      }
    } else if (status_rx == HAL_TIMEOUT)
    {
      continue;
    } else
    {
      Error_Handler();
    }
  }
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState  = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM      = 16;
  RCC_OscInitStruct.PLL.PLLN      = 128;
  RCC_OscInitStruct.PLL.PLLP      = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4U;
  RCC_OscInitStruct.PLL.PLLR = 2U;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct,  FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LD1_Pin|LD3_Pin|LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : LD1_Pin LD3_Pin LD2_Pin */
  GPIO_InitStruct.Pin = LD1_Pin|LD3_Pin|LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}
/* Private functions ---------------------------------------------------------*/
static void MX_USART3_UART_Init(void)
{
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 115200;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  huart3.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;

  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_ETH_Init(void)
{
  heth.Instance = ETH;
  heth.Init.MACAddr = MAC_Addr;
  heth.Init.AutoNegotiation = ETH_AUTONEGOTIATION_ENABLE;
  heth.Init.MediaInterface = ETH_MEDIA_INTERFACE_RMII;
  heth.Init.RxMode = ETH_RXPOLLING_MODE;
  heth.Init.ChecksumMode = ETH_CHECKSUM_BY_SOFTWARE;
  heth.Init.PhyAddress = LAN8742A_PHY_ADDRESS;

  if (HAL_ETH_Init(&heth) != HAL_OK)
  {
    Error_Handler();
  }

  HAL_StatusTypeDef status_eth_phy1, status_eth_phy2;
  status_eth_phy1 = HAL_ETH_ReadPHYRegister(&heth, 2U, &phy_id1);
  status_eth_phy2 = HAL_ETH_ReadPHYRegister(&heth, 3U, &phy_id2);

  if (status_eth_phy1 != HAL_OK || status_eth_phy2 != HAL_OK)
  {
    Error_Handler();
  }

  if (HAL_ETH_DMARxDescListInit(&heth, rx_descriptors, &rx_buffer[0][0], ETH_RXBUFNB) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_ETH_DMATxDescListInit(&heth, tx_descriptors, &tx_buffer[0][0], ETH_TXBUFNB) != HAL_OK)
  {
    Error_Handler();
  }

  __DMB(); /* Ensure all memory accesses are complete before starting the DMA. */
  if (HAL_ETH_Start(&heth) != HAL_OK)
  {
    Error_Handler();
  }

  return;

}

static void Ethernet_Poll(void)
{
  ETH_DMADescTypeDef *dmarxdesc;

  if (HAL_ETH_GetReceivedFrame(&heth) != HAL_OK)
  {
    return;
  }

  __NOP(); /* Breakpoint location: inspect frame before releasing it. */
  dmarxdesc = heth.RxFrameInfos.FSRxDesc;

  /* Return this frame's descriptors to DMA. */
  __DMB(); /* Ensure all memory accesses are complete before updating the OWN bit. */
  for (uint32_t i = 0; i < heth.RxFrameInfos.SegCount; i++)
  {
    dmarxdesc->Status |= ETH_DMARXDESC_OWN;
    dmarxdesc = (ETH_DMADescTypeDef *)(dmarxdesc->Buffer2NextDescAddr);
  }
  __DMB(); /* Ensure all memory accesses are complete before updating the DMA registers. */

  heth.RxFrameInfos.SegCount = 0;

  /*resume reception if DMA ran out of available buffers*/

  if ((heth.Instance->DMASR & ETH_DMASR_RBUS) != 0U)
  {
    /* Clear RBUS ETHERNET DMA flag */
    heth.Instance->DMASR = ETH_DMASR_RBUS;
    /* Resume DMA reception */
    heth.Instance->DMARPDR = 0U;
  }
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
}
#endif /* USE_FULL_ASSERT */


static err_t ethernetif_init(struct netif *netif)
{
    netif->hwaddr_len = 6U /* Ethernet MAC address length */;

    for (uint32_t i = 0; i < 6U; i++)
    {
        /* Copy byte i from MAC_Addr into netif->hwaddr. */
        netif->hwaddr[i] = MAC_Addr[i];
    }

    netif->mtu = 1500U /* Ethernet MTU */;
    netif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP | NETIF_FLAG_ETHERNET;
    netif->output = etharp_output;
    netif->linkoutput = low_level_output;

     return ERR_OK;


}

static err_t low_level_output(struct netif *netif, struct pbuf *p)
{
    (void)netif;

    
    //check if the tx descriptor is owned by the DMA
    if (heth.TxDesc->Status & ETH_DMATXDESC_OWN)
    {
      return ERR_BUF;
    }

    //check if the pbuf length is valid
    if ((p->tot_len == 0U) || (p->tot_len > ETH_TX_BUF_SIZE))
    {
      return ERR_BUF;
    }
  
    //copy the pbuf data into the tx buffer
    u16_t copied = pbuf_copy_partial(p, (void *)heth.TxDesc->Buffer1Addr, p->tot_len, 0U);


    //Verify copied byte count.
    if (copied != p->tot_len)
    {
      return ERR_BUF;
    }

    //Order memory writes before DMA handoff
    __DMB();

    //Submit frame through HAL
    if (HAL_ETH_TransmitFrame(&heth, p->tot_len) != HAL_OK)
    {
      return ERR_IF;
    }

    //Return appropriate lwIP status
    return ERR_OK;
}