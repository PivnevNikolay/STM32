/*-----------------------------------------------------------------------
 *
 *  @file Blink_SysTick_PLL.c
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
 *  |       PC.13| ----> LED (Active Low)
 *  |            |
 *  |            |
 *  |            |
 *  |      +3.3V |
 *  |        GND |
 *
 *  В настройках препроцессора проекта: STM32F401xC.
 *  Макросы SET_BIT, CLEAR_BIT, READ_BIT, CLEAR_REG, WRITE_REG,
 *  READ_REG и MODIFY_REG определены в файле stm32f4xx.h.
 *
 *  Тактирование: HSI 16 МГц -> PLL -> SYSCLK 84 МГц.
 *  HCLK = 84 МГц, PCLK1 = 42 МГц, PCLK2 = 84 МГц.
 *  SysTick: источник HCLK, прерывание каждые 1 мс.
 *  Светодиод: включён 500 мс, выключен 500 мс.
 *
 *  Пример предназначен для запуска после сброса.
 *  Настройка FLASH на 2 WS рассчитана на VDD = 2,7–3,6 В.
 *
 *\ author + idea        ScuratovaAnna
 *\ сode debugging       PivnevNikolay
 */

#include "stm32f4xx.h"

/*-----------------------------------------------------------------------
 * GPIO: значения битового поля MODER[1:0]
 *-----------------------------------------------------------------------*/
#define Input_mode                       (0x0UL)
#define General_purpose_output_mode      (0x1UL)
#define Alternate_function_mode          (0x2UL)
#define Analog_mode                      (0x3UL)

/*-----------------------------------------------------------------------
 * GPIO: значения битового поля OTYPER
 *-----------------------------------------------------------------------*/
#define Output_push_pull                 (0x0UL)
#define Output_open_drain                (0x1UL)

/*-----------------------------------------------------------------------
 * GPIO: значения битового поля OSPEEDR[1:0]
 *-----------------------------------------------------------------------*/
#define Low_speed                        (0x0UL)
#define Medium_speed                     (0x1UL)
#define High_speed                       (0x2UL)
#define Very_high_speed                  (0x3UL)

/*-----------------------------------------------------------------------
 * GPIO: значения битового поля PUPDR[1:0]
 *-----------------------------------------------------------------------*/
#define No_pull_up_No_pull_down           (0x0UL)
#define Pull_up                          (0x1UL)
#define Pull_down                        (0x2UL)

/*-----------------------------------------------------------------------
 * PWR: значения битового поля VOS[1:0]
 *-----------------------------------------------------------------------*/
#define Voltage_scale_3                  (0x1UL)     // HCLK до 60 МГц
#define Voltage_scale_2                  (0x2UL)     // HCLK до 84 МГц

/*-----------------------------------------------------------------------
 * RCC: параметры PLL
 *
 * HSI     = 16 МГц
 * VCO_IN  = HSI / PLL_M = 16 / 16 = 1 МГц
 * VCO_OUT = VCO_IN * PLL_N = 1 * 336 = 336 МГц
 * SYSCLK  = VCO_OUT / PLL_P = 336 / 4 = 84 МГц
 * PLL48   = VCO_OUT / PLL_Q = 336 / 7 = 48 МГц (номинально)
 *
 * Для STM32F401 диапазон частоты VCO_OUT: 192–432 МГц.
 * USB в этом примере не используется.
 *-----------------------------------------------------------------------*/
#define PLL_M                            (16UL)
#define PLL_N                            (336UL)
#define PLL_P                            (4UL)       // Фактический делитель VCO
#define PLL_Q                            (7UL)

/* Поле PLLP кодирует делители /2, /4, /6, /8 значениями 0, 1, 2, 3. */
#define PLL_P_Encoding                   ((PLL_P / 2UL) - 1UL)

/*-----------------------------------------------------------------------
 * SysTick и время мигания
 *-----------------------------------------------------------------------*/
#define SYSTICK_FREQ                     (1000UL)    // Частота прерываний SysTick, Гц
#define LED_DELAY_MS                     (100UL)     // Длительность одного состояния LED, мс

/* Счётчик миллисекунд, изменяемый обработчиком прерывания SysTick. */
static volatile uint32_t systick_ms = 0UL;

/*-----------------------------------------------------------------------
 * Настройка тактирования: HSI -> PLL -> SYSCLK 84 МГц
 *-----------------------------------------------------------------------*/
void RCC_INIT_HSI_PLL(void) {
  SET_BIT(RCC->CR, RCC_CR_HSION);                             // Включение HSI 16 МГц

  while (READ_BIT(RCC->CR, RCC_CR_HSIRDY) == 0UL) {           // Ожидание готовности HSI
  }

  /* Перед выключением PLL переключаем SYSCLK на HSI.
   * Это исключает попытку отключить PLL, если он уже является SYSCLK.
   */
  MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_HSI);         // Источник SYSCLK = HSI

  while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI) {
  }

  CLEAR_BIT(RCC->CR, RCC_CR_PLLON);                           // Выключение основной PLL

  while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) != 0UL) {           // Ожидание остановки PLL
  }

  /* PLL и PLLI2S используют общие PLLM и PLLSRC.
   * В данном примере PLLI2S не используется.
   */
  CLEAR_BIT(RCC->CR, RCC_CR_PLLI2SON);                        // Выключение PLLI2S

  while (READ_BIT(RCC->CR, RCC_CR_PLLI2SRDY) != 0UL) {
  }

  /* PWR: настройка внутреннего регулятора напряжения. */
  SET_BIT(RCC->APB1ENR, RCC_APB1ENR_PWREN);                   // Включение тактирования PWR
  (void)READ_REG(RCC->APB1ENR);                              // Обратное чтение после включения

  MODIFY_REG(PWR->CR, PWR_CR_VOS,
             Voltage_scale_2 << PWR_CR_VOS_Pos);              // VOS = 10: Scale 2, до 84 МГц

  /* FLASH: увеличиваем задержку до переключения SYSCLK на 84 МГц. */
  MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY,
             FLASH_ACR_LATENCY_2WS);                          // 2 WS при VDD = 2,7–3,6 В

  while (READ_BIT(FLASH->ACR, FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_2WS) {
  }

  SET_BIT(FLASH->ACR, FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN);

  /* Делители шин устанавливаем до повышения частоты SYSCLK.
   * Имена RCC_CFGR_*_DIVx уже содержат нужные позиции битов (CMSIS).
   */
  MODIFY_REG(RCC->CFGR,
             RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2,
             RCC_CFGR_HPRE_DIV1 |                            // HCLK  = 84 МГц / 1 = 84 МГц
             RCC_CFGR_PPRE1_DIV2 |                           // PCLK1 = 84 МГц / 2 = 42 МГц
             RCC_CFGR_PPRE2_DIV1);                           // PCLK2 = 84 МГц / 1 = 84 МГц

  /* PLLCFGR: сначала очищается маска изменяемых полей,
   * затем записываются параметры PLL и источник HSI (PLLSRC = 0).
   */
  MODIFY_REG(RCC->PLLCFGR,
             RCC_PLLCFGR_PLLM | RCC_PLLCFGR_PLLN |
             RCC_PLLCFGR_PLLP | RCC_PLLCFGR_PLLQ |
             RCC_PLLCFGR_PLLSRC,
             (PLL_M          << RCC_PLLCFGR_PLLM_Pos) |
             (PLL_N          << RCC_PLLCFGR_PLLN_Pos) |
             (PLL_P_Encoding << RCC_PLLCFGR_PLLP_Pos) |
             (PLL_Q          << RCC_PLLCFGR_PLLQ_Pos) |
             RCC_PLLCFGR_PLLSRC_HSI);

  SET_BIT(RCC->CR, RCC_CR_PLLON);                             // Запуск PLL

  while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) == 0UL) {           // Ожидание готовности PLL
  }

  /* Scale 2 вступает в силу после включения PLL.
   * Перед повышением SYSCLK дожидаемся готовности регулятора PWR.
   */
  while (READ_BIT(PWR->CSR, PWR_CSR_VOSRDY) == 0UL) {
  }

  MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL);         // Источник SYSCLK = PLL

  while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {
  }

  SystemCoreClockUpdate();                                    // SystemCoreClock = 84000000 (номинально)
}

/*-----------------------------------------------------------------------
 * Инициализация GPIOC, вывод PC13
 *-----------------------------------------------------------------------*/
void PORTC_13_INIT_Led(void) {
  SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOCEN);                 // Запуск тактирования порта C
  (void)READ_REG(RCC->AHB1ENR);                               // Обратное чтение после включения

  WRITE_REG(GPIOC->BSRR, GPIO_BSRR_BS13);                                                             // Начальный уровень PC13 = 1 (LED OFF)
  MODIFY_REG(GPIOC->OTYPER, GPIO_OTYPER_OT13, Output_push_pull << GPIO_OTYPER_OT13_Pos);              // Push-Pull
  MODIFY_REG(GPIOC->OSPEEDR, GPIO_OSPEEDR_OSPEED13, Low_speed << GPIO_OSPEEDR_OSPEED13_Pos);          // Low Speed с учётом ограничений PC13
  MODIFY_REG(GPIOC->PUPDR, GPIO_PUPDR_PUPD13, No_pull_up_No_pull_down << GPIO_PUPDR_PUPD13_Pos);      // Без подтяжки
  /* MODER настраиваем последним, когда тип, скорость и уровень уже заданы. */
  MODIFY_REG(GPIOC->MODER, GPIO_MODER_MODE13, General_purpose_output_mode << GPIO_MODER_MODE13_Pos);  // Выход
}

/*-----------------------------------------------------------------------
 * Инициализация SysTick: источник HCLK, период 1 мс
 *-----------------------------------------------------------------------*/
void SYSTICK_INIT(void) {
  CLEAR_REG(SysTick->CTRL);                                  // Остановка SysTick, запрет его прерывания

  /* При SystemCoreClock = 84 МГц:
   * LOAD = 84 000 000 / 1000 - 1 = 83 999 (0x0001481F).
   * Частота прерываний SysTick = HCLK / (LOAD + 1).
   */
  WRITE_REG(SysTick->LOAD, (SystemCoreClock / SYSTICK_FREQ) - 1UL);
  CLEAR_REG(SysTick->VAL);                                   // Обнуление счётчика и флага COUNTFLAG
  systick_ms = 0UL;                                          // Начальное значение программного счётчика

  /* CTRL: CLKSOURCE = 1 (HCLK), TICKINT = 1, ENABLE = 1.
   * Прямая запись не требует чтения CTRL, сбрасывающего COUNTFLAG.
   */
  WRITE_REG(SysTick->CTRL,
            SysTick_CTRL_CLKSOURCE_Msk |
            SysTick_CTRL_TICKINT_Msk |
            SysTick_CTRL_ENABLE_Msk);
}

/*-----------------------------------------------------------------------
 * Обработчик прерывания SysTick (вызывается каждые 1 мс)
 *-----------------------------------------------------------------------*/
void SysTick_Handler(void) {
  systick_ms++;                                              // Увеличение счётчика миллисекунд
}

/*-----------------------------------------------------------------------
 * Программная блокирующая задержка на основе аппаратного SysTick
 *
 * Беззнаковое вычитание сохраняет корректность при переполнении
 * 32-битного счётчика миллисекунд.
 * Для работы Delay_ms прерывание SysTick должно быть разрешено.
 *-----------------------------------------------------------------------*/
static void Delay_ms(uint32_t ms) {
  uint32_t start = systick_ms;

  while ((systick_ms - start) < ms) {
    __NOP();                                                 // Ожидание заданного времени
  }
}

/*-----------------------------------------------------------------------
 * Главная функция программы
 *-----------------------------------------------------------------------*/
int main(void) {
  RCC_INIT_HSI_PLL();                                        // Настройка тактирования на 84 МГц
  PORTC_13_INIT_Led();                                       // Инициализация светодиода PC13
  SYSTICK_INIT();                                            // Запуск системного таймера с периодом 1 мс

  while (1) {
    WRITE_REG(GPIOC->BSRR, GPIO_BSRR_BR13);                   // PC13 = 0: LED ON
    Delay_ms(LED_DELAY_MS);                                  // Задержка 500 мс

    WRITE_REG(GPIOC->BSRR, GPIO_BSRR_BS13);                   // PC13 = 1: LED OFF
    Delay_ms(LED_DELAY_MS);                                  // Задержка 500 мс
  }
}

/************************ End of file ************************/
