
/*-----------------------------------------------------------------------
 *
 *  @file Blink_PC13.c
 *
 *  Microcontroller : STM32F401RCT6
 *  IDE             : SEGGER Embedded Studio for ARM 7.32a
 *  Debugger        : Ozone V3.38c
 *  Project         : 000_Blink_PC13
 *
 *   STM32F401RCT6
 *   ------------
 *  |            |
 *  |            |
 *  |            |
 *  |       PC.13| ---->  LED
 *  |            |
 *  |            |
 *  |            |
 *  |      +3.3V |
 *  |        GND |
 *
 *  В настройках препроцессора проекта: STM32F401xC.
 *  Макросы SET_BIT, CLEAR_BIT, READ_BIT, WRITE_REG, MODIFY_REG
 *  определены в стандартном заголовочном файле stm32f4xx.h.
 *
 *
 *\ author + idea        ScuratovaAnna
 *\ сode debugging       PivnevNikolay
 */

#include "stm32f4xx.h"

#define Input_mode                       (0x0UL)
#define General_purpose_output_mode      (0x1UL)
#define Alternate_function_mode          (0x2UL)
#define Analog_mode                      (0x3UL)

#define Output_push_pull                 (0x0UL)
#define Output_open_drain                (0x1UL)

#define Low_speed                        (0x0UL)
#define Medium_speed                     (0x1UL)
#define High_speed                       (0x2UL)
#define Very_high_speed                  (0x3UL)

#define No_pull_up_No_pull_down          (0x0UL)
#define Pull_up                          (0x1UL)
#define Pull_down                        (0x2UL)

/* Количество итераций программной задержки */
#define DELAY_COUNT                      (100000UL)

/*-----------------------------------------------------------------------
 * Инициализация GPIOC, вывод PC13
 *-----------------------------------------------------------------------*/
static void PORTC_13_INIT_Led(void) {
  SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOCEN);                                                        // Запуск тактирования порта C
  (void)READ_REG(RCC->AHB1ENR);                                                                      // Обратное чтение: запись дошла до периферии
  MODIFY_REG(GPIOC->MODER, GPIO_MODER_MODE13, General_purpose_output_mode << GPIO_MODER_MODE13_Pos); // Настройка GPIOC пин 13 на выход (output mode)
  MODIFY_REG(GPIOC->OTYPER, GPIO_OTYPER_OT13, Output_push_pull << GPIO_OTYPER_OT13_Pos);             // Настройка GPIOC пин 13 в режим Push-Pull
  MODIFY_REG(GPIOC->OSPEEDR, GPIO_OSPEEDR_OSPEED13, High_speed << GPIO_OSPEEDR_OSPEED13_Pos);        // Настройка GPIOC пин 13 в режим High_speed
  MODIFY_REG(GPIOC->PUPDR, GPIO_PUPDR_PUPD13, No_pull_up_No_pull_down << GPIO_PUPDR_PUPD13_Pos);     // Настройка GPIOC пин 13 в режим No_pull_up_No_pull_down
}

static void Delay(volatile uint32_t count) {
  while (count != 0U) {
    __NOP();
    count--;
  }
}

int main(void) {
  /* Инициализация вывода PC13 */
  PORTC_13_INIT_Led();

  while (1) {
    /* PC13 = 0: включение светодиода */
    WRITE_REG(GPIOC->BSRR, GPIO_BSRR_BR13);
    Delay(DELAY_COUNT);

    /* PC13 = 1: выключение светодиода */
    WRITE_REG(GPIOC->BSRR, GPIO_BSRR_BS13);
    Delay(DELAY_COUNT);
  }
}

/************************ End of file ************************/
