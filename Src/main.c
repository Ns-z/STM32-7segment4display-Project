/*
 * main.c
 *
 *  Created on: 8 Ara 2026
 *      Author: enesg
 *
 *  STM32G031 sensor node (NUCLEO-G031K8), bare-metal CMSIS, HAL yok
 *
 *  TIM3 interrupt  -> 4 digit 7 segment multiplexing (1 kHz)
 *  TIM1 TRGO2      -> ADC1 (sicaklik + VREFINT, 16x oversampling) -> DMA1 kanal 1 (circular)
 *  DMA1 kanal 2    -> USART2 TX log (1 Hz)
 *  EXTI0           -> PB0'daki buton ekran gorunumunu degistirir
 *  IWDG            -> sadece display interrupt'i VE ADC DMA birlikte calisiyorsa beslenir
 *
 *  Ana dongu WFI'da uyur, sadece interrupt'larin biraktigi flag'leri isler.
 */
#include "stm32g031xx.h"
#include "stm32g0xx.h"
#include "SysTickTime.h"
#include "DisplayMultiplexer.h"
#include "AdcTemperature.h"
#include "UartDma.h"
#include "ButtonController.h"
#include "WatchdogController.h"

#define ADC_SAMPLE_FREQUENCY_HZ 10
#define UART_PERIOD_MS 1000U
#define WATCHDOG_CHECK_PERIOD_MS 500U
#define UART_MESSAGE_SIZE 48

// ekran gorunumleri, buton ile sirayla degisir
#define VIEW_TEMPERATURE 0 // 25.3 (derece)
#define VIEW_VDDA 1        // 3291 (mV)
#define VIEW_UPTIME 2      // saniye
#define VIEW_COUNT 3

/*
 * snprintf kullanmiyoruz: newlib'in stdio kismi projeye girmesin, RAM ve flash kucuk kalsin.
 * Asagidaki iki fonksiyon buffer'a yazi ekler, yeni pozisyonu dondurur.
 * Buffer dolarsa fazlasi yazilmaz (tasma olmaz).
 */
static int TextAppender(char *buffer, int position, const char *text) {

	while (*text != '\0' && position < UART_MESSAGE_SIZE) {
		buffer[position] = *text;
		position++;
		text++;
	}

	return position;
}

// int sayiyi decimal yazi olarak ekler: -52 -> "-52"
static int NumberAppender(char *buffer, int position, int number) {

	char digitText[12];
	int digitCount = 0;
	unsigned int absoluteNumber = (number < 0) ? (0U - (unsigned int) number) : (unsigned int) number;

	// rakamlari sondan basa dogru cikar
	do {
		digitText[digitCount] = (char) ('0' + (absoluteNumber % 10U));
		absoluteNumber /= 10U;
		digitCount++;
	} while (absoluteNumber > 0U);

	if (number < 0) {
		position = TextAppender(buffer, position, "-");
	}

	// ters sirada yaz (en buyuk basamak once)
	while (digitCount > 0 && position < UART_MESSAGE_SIZE) {
		digitCount--;
		buffer[position] = digitText[digitCount];
		position++;
	}

	return position;
}

// "T=25.3 C VDDA=3291 mV up=42 s\r\n" satirini hazirlar, uzunlugunu dondurur
static int UartMessageBuilder(char *buffer) {

	int temperatureDeciCelsius = TemperatureDeciCelsiusGet();
	int absoluteTemperature = (temperatureDeciCelsius < 0) ? -temperatureDeciCelsius : temperatureDeciCelsius;
	int messageLength = 0;

	messageLength = TextAppender(buffer, messageLength, "T=");

	if (temperatureDeciCelsius < 0) {
		messageLength = TextAppender(buffer, messageLength, "-");
	}

	messageLength = NumberAppender(buffer, messageLength, absoluteTemperature / 10);
	messageLength = TextAppender(buffer, messageLength, ".");
	messageLength = NumberAppender(buffer, messageLength, absoluteTemperature % 10);
	messageLength = TextAppender(buffer, messageLength, " C VDDA=");
	messageLength = NumberAppender(buffer, messageLength, VddaMilliVoltGet());
	messageLength = TextAppender(buffer, messageLength, " mV up=");
	messageLength = NumberAppender(buffer, messageLength, (int) (MillisGet() / 1000U));
	messageLength = TextAppender(buffer, messageLength, " s\r\n");

	return messageLength;
}

static void ViewShower(int view) {

	switch (view) {

	case VIEW_TEMPERATURE:
		NumberShower(TemperatureDeciCelsiusGet(), 1);
		break;
	case VIEW_VDDA:
		NumberShower(VddaMilliVoltGet(), 0);
		break;
	default:
		NumberShower((int) (MillisGet() / 1000U), 0);
		break;
	}
}

int main(void) {

	static char uartMessage[UART_MESSAGE_SIZE];
	static const char watchdogResetMessage[] = "RESET: watchdog\r\n";

	// reset sebebi en basta okunmali, sonra flag'ler temizleniyor
	int resetByWatchdog = WatchdogResetCheck();

	// TimeInit ADC'den once gelmeli, AdcTemperatureInit icindeki DelayMs SysTick'e bagli
	TimeInit();
	DisplayInit();
	TextShower("INIT");
	UartDmaInit();
	ButtonInit();
	AdcTemperatureInit(ADC_SAMPLE_FREQUENCY_HZ);

	if (resetByWatchdog != 0) {
		UartDmaSend(watchdogResetMessage, (uint16_t) (sizeof(watchdogResetMessage) - 1U));
	}

	// ilk gecerli ornek gelene kadar bekle
	while (AdcSampleCountGet() == 0U) {
		__WFI();
	}

	// watchdog en son aciliyor, baslatma sirasinda gereksiz reset atmasin
	WatchdogInit();

	int currentView = VIEW_TEMPERATURE;
	uint32_t lastShownSampleCount = 0U;
	uint32_t lastUartMillis = MillisGet();
	uint32_t lastWatchdogMillis = MillisGet();
	uint32_t watchdogLastDisplayTick = DisplayTickCountGetter();
	uint32_t watchdogLastSampleCount = AdcSampleCountGet();

	while (1) {

		// bir interrupt gelene kadar uyu
		__WFI();

		if (ButtonPressedCheck() != 0) {

			currentView = (currentView + 1) % VIEW_COUNT;
			lastShownSampleCount = 0U; // ekranin hemen yenilenmesi icin
		}

		// yeni ADC ornegi geldiyse ekrani guncelle
		uint32_t sampleCount = AdcSampleCountGet();

		if (sampleCount != lastShownSampleCount) {
			lastShownSampleCount = sampleCount;
			ViewShower(currentView);
		}

		// 1 Hz UART log
		// "-=" degil "+=": is gecikse bile ortalama hiz tam 1 Hz kalir (kayma olmaz)
		if ((MillisGet() - lastUartMillis) >= UART_PERIOD_MS) {

			lastUartMillis += UART_PERIOD_MS;

			int messageLength = UartMessageBuilder(uartMessage);

			// onceki gonderim hala suruyorsa bu satir atlanir
			if (messageLength > 0) {
				UartDmaSend(uartMessage, (uint16_t) messageLength);
			}
		}

		// watchdog kontrolu: display interrupt'i VE ADC DMA ikisi de ilerlediyse besle
		if ((MillisGet() - lastWatchdogMillis) >= WATCHDOG_CHECK_PERIOD_MS) {

			lastWatchdogMillis = MillisGet();

			uint32_t displayTick = DisplayTickCountGetter();
			uint32_t adcSampleNow = AdcSampleCountGet();

			if (displayTick != watchdogLastDisplayTick && adcSampleNow != watchdogLastSampleCount) {
				WatchdogKick();
			}

			watchdogLastDisplayTick = displayTick;
			watchdogLastSampleCount = adcSampleNow;
		}
	}
}
