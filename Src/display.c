#include "display.h"
#include "stm32g0xx.h"

/* 7-segment bit order: bit0 = A ... bit6 = G, bit7 = DP */
#define SEG_A  0x01U
#define SEG_D  0x08U
#define SEG_G  0x40U
#define SEG_DP 0x80U

#define SEG_PIN_SHIFT 1U                         /* A..DP = PB1..PB8 */
#define SEG_PIN_MASK  (0xFFU << SEG_PIN_SHIFT)

static const uint16_t k_digitPin[DISPLAY_DIGITS] = {
    (1U << 0), (1U << 1), (1U << 4), (1U << 5)   /* index 0 = rightmost digit */
};
#define DIGIT_PIN_MASK ((1U << 0) | (1U << 1) | (1U << 4) | (1U << 5))

static const uint8_t k_digits[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};
/* A..Z; letters a 7-segment cannot show sensibly are blank (K, M, V, W, X) */
static const uint8_t k_alpha[26] = {
    0x77, 0x7C, 0x39, 0x5E, 0x79, 0x71, 0x3D, 0x76, 0x06, 0x1E, 0x00, 0x38, 0x00,
    0x54, 0x5C, 0x73, 0x67, 0x50, 0x6D, 0x78, 0x3E, 0x00, 0x00, 0x00, 0x6E, 0x5B
};

static volatile uint8_t  s_frame[DISPLAY_DIGITS];
static volatile uint32_t s_ticks;

static uint8_t Glyph(char c)
{
    if (c >= '0' && c <= '9') return k_digits[c - '0'];
    if (c >= 'a' && c <= 'z') c = (char)(c - 32);
    if (c >= 'A' && c <= 'Z') return k_alpha[c - 'A'];
    if (c == '-') return SEG_G;
    if (c == '_') return SEG_D;
    return 0U;
}

void Display_Init(void)
{
    RCC->IOPENR |= RCC_IOPENR_GPIOAEN | RCC_IOPENR_GPIOBEN;

    /* PB1..PB8 outputs, all segments off (HIGH) */
    for (uint32_t p = 1U; p <= 8U; p++) {
        GPIOB->MODER = (GPIOB->MODER & ~(3U << (2U * p))) | (1U << (2U * p));
    }
    GPIOB->BSRR = SEG_PIN_MASK;

    /* PA0, PA1, PA4, PA5 outputs, all digits off (LOW) */
    const uint8_t digitPins[DISPLAY_DIGITS] = {0, 1, 4, 5};
    for (uint32_t i = 0U; i < DISPLAY_DIGITS; i++) {
        uint32_t p = digitPins[i];
        GPIOA->MODER = (GPIOA->MODER & ~(3U << (2U * p))) | (1U << (2U * p));
    }
    GPIOA->BRR = DIGIT_PIN_MASK;

    /* TIM3: 1 MHz counter, update every 1 ms */
    RCC->APBENR1 |= RCC_APBENR1_TIM3EN;
    TIM3->PSC  = (SystemCoreClock / 1000000U) - 1U;
    TIM3->ARR  = 1000U - 1U;
    TIM3->EGR  = TIM_EGR_UG;
    TIM3->SR   = 0U;
    TIM3->DIER = TIM_DIER_UIE;
    NVIC_SetPriority(TIM3_IRQn, 1);
    NVIC_EnableIRQ(TIM3_IRQn);
    TIM3->CR1  = TIM_CR1_CEN;
}

/* One digit per interrupt: blank -> change segments -> enable next digit.
 * Blanking first prevents ghosting on the neighbouring digit. */
void TIM3_IRQHandler(void)
{
    static uint8_t d;

    if (TIM3->SR & TIM_SR_UIF) {
        TIM3->SR = ~TIM_SR_UIF;                 /* rc_w0: write 0 to clear */

        GPIOA->BRR = DIGIT_PIN_MASK;            /* all digits off */

        uint32_t on  = ((uint32_t)s_frame[d]) << SEG_PIN_SHIFT;   /* lit = pin LOW */
        uint32_t off = (~on) & SEG_PIN_MASK;
        GPIOB->BSRR  = (on << 16U) | off;       /* one atomic write for all 8 segments */

        GPIOA->BSRR = k_digitPin[d];            /* digit on */

        d = (uint8_t)((d + 1U) % DISPLAY_DIGITS);
        s_ticks++;
    }
}

void Display_PrintInt(int32_t value, uint8_t decimals)
{
    uint8_t  out[DISPLAY_DIGITS] = {0};
    uint32_t u = (value < 0) ? (uint32_t)(-value) : (uint32_t)value;
    uint32_t n = 0U;
    uint32_t minDigits = (uint32_t)decimals + 1U;      /* 5 with 1 decimal -> "0.5" */

    while ((u > 0U || n < minDigits) && n < DISPLAY_DIGITS) {
        out[n] = k_digits[u % 10U];
        if (decimals > 0U && n == decimals) out[n] |= SEG_DP;
        u /= 10U;
        n++;
    }

    if (u > 0U || (value < 0 && n >= DISPLAY_DIGITS)) {  /* does not fit: "----" */
        for (uint32_t i = 0U; i < DISPLAY_DIGITS; i++) out[i] = SEG_G;
    } else if (value < 0) {
        out[n] = SEG_G;                                  /* minus sign */
    }

    for (uint32_t i = 0U; i < DISPLAY_DIGITS; i++) s_frame[i] = out[i];
}

void Display_PrintText(const char *s)
{
    uint8_t out[DISPLAY_DIGITS] = {0};
    for (uint32_t i = 0U; i < DISPLAY_DIGITS && s[i] != '\0'; i++) {
        out[DISPLAY_DIGITS - 1U - i] = Glyph(s[i]);      /* s[0] = leftmost digit */
    }
    for (uint32_t i = 0U; i < DISPLAY_DIGITS; i++) s_frame[i] = out[i];
}

uint32_t Display_TickCount(void)
{
    return s_ticks;
}
