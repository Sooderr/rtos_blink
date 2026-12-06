#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"

#define RCC_AHB1ENR (*(volatile uint32_t*)0x40023830U)
#define RCC_APB1ENR (*(volatile uint32_t*)0x40023840U)

#define GPIOA_MODER (*(volatile uint32_t*)0x40020000U)
#define GPIOA_ODR (*(volatile uint32_t*)0x40020014U)
#define GPIOA_AFRL (*(volatile uint32_t*)0x40020020U)

#define USART2_BRR (*(volatile uint32_t*)0x40004408U)
#define USART2_CR1 (*(volatile uint32_t*)0x4000440CU)
#define USART2_SR  (*(volatile uint32_t*)0x40004400U)
#define USART2_DR  (*(volatile uint32_t*)0x40004404U)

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

void task_led(void *arg) {
	(void) arg;
	for (;;) {
		GPIOA_ODR ^= (1U << 5);
		vTaskDelay(pdMS_TO_TICKS(500));
	}
}

void task_hello(void *arg) {
	(void) arg;
	for (;;) {
		uart_send_string("alive\r\n");
		for (volatile uint32_t d = 0; d < 2000000U; d++) {}for (volatile uint32_t d = 0; d < 2000000U; d++) {}
		//vTaskDelay(pdMS_TO_TICKS(1000));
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


	xTaskCreate(task_led , "led" , configMINIMAL_STACK_SIZE * 2 , NULL , 1 , NULL);
	xTaskCreate(task_hello , "hello" , configMINIMAL_STACK_SIZE * 2 , NULL , 2 , NULL);
	vTaskStartScheduler();
	while(1) {}
}
