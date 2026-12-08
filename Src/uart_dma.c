#include "uart_dma.h"
#include "stm32g0xx.h"

#define BAUDRATE         115200U
#define DMAMUX_REQ_USART2_TX 53U

static volatile bool s_busy;

void DMA1_Channel2_3_IRQHandler(void)
{
    if (DMA1->ISR & (DMA_ISR_TCIF2 | DMA_ISR_TEIF2)) {
        DMA1->IFCR = DMA_IFCR_CTCIF2 | DMA_IFCR_CTEIF2;
        DMA1_Channel2->CCR &= ~DMA_CCR_EN;
        s_busy = false;
    }
}

void Uart_Init(void)
{
    RCC->IOPENR  |= RCC_IOPENR_GPIOAEN;
    RCC->AHBENR  |= RCC_AHBENR_DMA1EN;
    RCC->APBENR1 |= RCC_APBENR1_USART2EN;

    /* PA2 = USART2_TX, alternate function 1 */
    GPIOA->MODER = (GPIOA->MODER & ~(3U << (2U * 2U))) | (2U << (2U * 2U));
    GPIOA->AFR[0] = (GPIOA->AFR[0] & ~(0xFU << (4U * 2U))) | (1U << (4U * 2U));

    USART2->BRR = (SystemCoreClock + (BAUDRATE / 2U)) / BAUDRATE;
    USART2->CR3 = USART_CR3_DMAT;
    USART2->CR1 = USART_CR1_TE | USART_CR1_UE;

    /* DMAMUX channel 1 serves DMA1 channel 2 */
    DMAMUX1_Channel1->CCR = DMAMUX_REQ_USART2_TX;
    DMA1_Channel2->CPAR   = (uint32_t)&USART2->TDR;
    DMA1_Channel2->CCR    = DMA_CCR_DIR | DMA_CCR_MINC | DMA_CCR_TCIE | DMA_CCR_TEIE;
    NVIC_SetPriority(DMA1_Channel2_3_IRQn, 3);
    NVIC_EnableIRQ(DMA1_Channel2_3_IRQn);
}

bool Uart_SendDma(const char *data, uint16_t len)
{
    if (s_busy || len == 0U) return false;

    s_busy = true;
    DMA1_Channel2->CCR  &= ~DMA_CCR_EN;
    DMA1->IFCR           = DMA_IFCR_CGIF2;
    DMA1_Channel2->CMAR  = (uint32_t)data;
    DMA1_Channel2->CNDTR = len;
    DMA1_Channel2->CCR  |= DMA_CCR_EN;
    return true;
}

bool Uart_IsBusy(void)
{
    return s_busy;
}
