#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#define RCC_AHB1ENR (*(volatile uint32_t*)0x40023830U)
#define RCC_APB1ENR (*(volatile uint32_t*)0x40023840U)

#define GPIOA_MODER (*(volatile uint32_t*)0x40020000U)
#define GPIOA_ODR (*(volatile uint32_t*)0x40020014U)
#define GPIOA_AFRL (*(volatile uint32_t*)0x40020020U)

#define USART2_BRR (*(volatile uint32_t*)0x40004408U)
#define USART2_CR1 (*(volatile uint32_t*)0x4000440CU)
#define USART2_SR  (*(volatile uint32_t*)0x40004400U)
#define USART2_DR  (*(volatile uint32_t*)0x40004404U)

QueueHandle_t q_data;

void uart_send_char(char c) {
	while ((USART2_SR & (1U << 7)) == 0) {

	}

	USART2_DR = c;
}

void uart_send_string(const char *s) {

	while (*s != '\0') {
		uart_send_char(*s);
		s++;
	}

}

void uart_send_int(int32_t n) {
	if (n < 0) {
		uart_send_char('-');
		n = -n;
	}

	if (n == 0) {
		uart_send_char('0');
		return;
	}

	char buf[10];
	uint32_t i = 0;

	while (n > 0) {
		buf[i] = '0' + (n % 10);   // последняя цифра → символ
		n = n / 10;                // отрезать последнюю цифру
		i++;
	}

	while (i > 0) {
		i--;                       // сначала шаг назад
		uart_send_char(buf[i]);    // потом отправить
	}

}

void task_led(void *arg) {
	(void) arg;
	for (;;) {
		GPIOA_ODR ^= (1U << 5);
		vTaskDelay(pdMS_TO_TICKS(500));
	}
}

void task_producer(void *arg) {

	(void) arg;
	uint32_t counter = 0;
	for (;;) {
		xQueueSend(q_data, &counter, 0);
		counter++;
		vTaskDelay(pdMS_TO_TICKS(200));
	}
}

void task_consumer(void *arg) {
	(void) arg;
	uint32_t value = 0;
	for (;;) {
		xQueueReceive(q_data, &value, portMAX_DELAY);
		uart_send_string("got= ");
		uart_send_int((int32_t) value);
		uart_send_string("\r\n");
	}
}

int main(void) {

	RCC_AHB1ENR |= (1U << 0);
	RCC_APB1ENR |= (1U << 17);   // USART2

	GPIOA_MODER &= ~(3U << 10);
	GPIOA_MODER |= (1U << 10);

	GPIOA_MODER &= ~(3U << 4);   // ластик: стереть поле PA2
	GPIOA_MODER |= (2U << 4);   // 10 = AF

	GPIOA_AFRL &= ~(0xFU << 8);
	GPIOA_AFRL |= (7U << 8);

	USART2_BRR = 139U;            // 115200 бод
	USART2_CR1 |= (1U << 3);      // TE: передатчик
	USART2_CR1 |= (1U << 13);     // UE: включить USART2

	q_data = xQueueCreate(5, sizeof(uint32_t));

	xTaskCreate(task_led, "led", configMINIMAL_STACK_SIZE * 2, NULL, 1, NULL);
	xTaskCreate(task_producer, "producer", configMINIMAL_STACK_SIZE * 2, NULL,
			2, NULL);
	xTaskCreate(task_consumer, "consumer", configMINIMAL_STACK_SIZE * 2, NULL,
			1, NULL);
	vTaskStartScheduler();
	while (1) {
	}
}
