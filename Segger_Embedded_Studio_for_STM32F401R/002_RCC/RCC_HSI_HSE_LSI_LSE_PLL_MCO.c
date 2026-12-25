/*-----------------------------------------------------------------------
 *
 *  @file RCC_HSI_HSE_LSI_LSE_PLL_MCO.c
 *
 *  Microcontroller : STM32F401RCT6
 *  IDE             : SEGGER Embedded Studio for ARM 7.32a
 *  Debugger        : Ozone V3.38c
 *
 *   STM32F401RCT6
 *   ------------
 *  |            |
 *  |            |
 *  |       PC.13| ----> LED (Active Low)
 *  |            |
 *  |            |
 *  |        PA.8| ----> MCO1 (AF0)
 *  |            |
 *  |            |
 *  |      +3.3V |
 *  |        GND |
 *
 *  В настройках препроцессора проекта: STM32F401xC.
 *  Макросы SET_BIT, CLEAR_BIT, READ_BIT, CLEAR_REG, WRITE_REG,
 *  READ_REG и MODIFY_REG определены в файле stm32f4xx.h.
 *
 *  Запуск после сброса. Питание 3,3 В. Кварцы HSE 25 МГц и LSE 32768 Гц.
 *  В проект включить system_stm32f4xx.c с HSE_VALUE=25000000UL.
 *  В таблице частоты шин указаны в МГц. HCLK во всех режимах равен SYSCLK.
 *
 *  CLOCK_SOURCE    SYSCLK   PCLK1   PCLK2   MCO1 на PA8       Задержка
 *  CLOCK_HSI          16      16      16    HSI / 4 = 4 МГц   SysTick
 *  CLOCK_HSE          25      25      25    HSE / 5 = 5 МГц   SysTick
 *  CLOCK_HSI_PLL      84      42      84    PLL / 4 = 21 МГц  SysTick
 *  CLOCK_HSE_PLL      84      42      84    PLL / 4 = 21 МГц  SysTick
 *  CLOCK_LSI          16      16      16    нет выхода LSI    __NOP()
 *  CLOCK_LSE          16      16      16    LSE / 1 = 32768 Гц __NOP()
 *
 *\ author + idea        ScuratovaAnna
 *\ сode debugging       PivnevNikolay
 */

#include "stm32f4xx.h"

#if !defined(STM32F401xC)
#error "Select STM32F401xC in the project preprocessor settings"
#endif

/*-----------------------------------------------------------------------
 * Выбор режима. Для смены режима изменяем только строку CLOCK_SOURCE.
 * Номера служат для препроцессора и не записываются в регистры RCC.
 *-----------------------------------------------------------------------*/
#define CLOCK_HSI                        (0x01UL)
#define CLOCK_HSE                        (0x02UL)
#define CLOCK_HSI_PLL                    (0x03UL)
#define CLOCK_HSE_PLL                    (0x04UL)
#define CLOCK_LSI                        (0x05UL)
#define CLOCK_LSE                        (0x06UL)

#ifndef CLOCK_SOURCE
#define CLOCK_SOURCE                     CLOCK_LSE//CLOCK_HSE_PLL
#endif

/* ES0222, п. 2.2.10. Переключение PC13 может мешать работе LSE.
 * Для проверки LSE без мигания задайте 0. PC13 останется в состоянии
 * после сброса. На остальные пять режимов эта настройка не влияет.
 */
#ifndef LSE_BLINK_ENABLE
#define LSE_BLINK_ENABLE                 (1UL)
#endif

#define USE_LED     ((CLOCK_SOURCE != CLOCK_LSE) || LSE_BLINK_ENABLE)
#define USE_SYSTICK ((CLOCK_SOURCE != CLOCK_LSI) && (CLOCK_SOURCE != CLOCK_LSE))
#define USE_PLL     ((CLOCK_SOURCE == CLOCK_HSI_PLL) || (CLOCK_SOURCE == CLOCK_HSE_PLL))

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
#define No_pull_up_No_pull_down          (0x0UL)
#define Pull_up                          (0x1UL)
#define Pull_down                        (0x2UL)

/*-----------------------------------------------------------------------
 * PWR: значения битового поля VOS[1:0]
 *-----------------------------------------------------------------------*/
#define Voltage_scale_3                  (0x1UL)     // HCLK до 60 МГц
#define Voltage_scale_2                  (0x2UL)     // HCLK до 84 МГц


/*-----------------------------------------------------------------------
 * MCO1[22:21] и MCO1PRE[26:24] регистра RCC_CFGR.
 * Коды полей задаём без сдвига. Делители /1, /2, /3, /4, /5 имеют
 * коды 000, 100, 101, 110, 111. Делителя /21 у MCO1 нет.
 *-----------------------------------------------------------------------*/
#define MCO1_HSI                         (0x0UL)
#define MCO1_LSE                         (0x1UL)
#define MCO1_HSE                         (0x2UL)
#define MCO1_PLL                         (0x3UL)
#define MCO1_DIV1                        (0x0UL)
#define MCO1_DIV4                        (0x6UL)
#define MCO1_DIV5                        (0x7UL)

#if CLOCK_SOURCE == CLOCK_HSI
#define MCO1_SOURCE                      MCO1_HSI
#define MCO1_DIVIDER                     MCO1_DIV4
#elif CLOCK_SOURCE == CLOCK_HSE
#define MCO1_SOURCE                      MCO1_HSE
#define MCO1_DIVIDER                     MCO1_DIV5
#elif USE_PLL
#define MCO1_SOURCE                      MCO1_PLL
#define MCO1_DIVIDER                     MCO1_DIV4
#elif CLOCK_SOURCE == CLOCK_LSE
#define MCO1_SOURCE                      MCO1_LSE
#define MCO1_DIVIDER                     MCO1_DIV1
#elif CLOCK_SOURCE != CLOCK_LSI
#error "Invalid CLOCK_SOURCE"
#endif

#define LED_DELAY_MS                     (500UL)
#if USE_SYSTICK
#define SYSTICK_FREQ                     (1000UL)
static volatile uint32_t systick_ms = 0UL;
#else
/* Приблизительно для HSI 16 МГц. Время зависит от оптимизации цикла. */
#define NOP_LOOPS_PER_MS                 (3000UL)
#endif

/*-----------------------------------------------------------------------
 * Общий начальный режим. При работе от LSI или LSE ядро также остаётся
 * на HSI. Поле SW задаёт источник, поле SWS подтверждает переключение.
 *-----------------------------------------------------------------------*/
static void RCC_INIT_HSI(void) {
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

  MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2,
             RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV1 | RCC_CFGR_PPRE2_DIV1);

  MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_0WS);
  while (READ_BIT(FLASH->ACR, FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_0WS) {
  }
}

#if (CLOCK_SOURCE == CLOCK_HSE) || (CLOCK_SOURCE == CLOCK_HSE_PLL)
/* Кварцевый резонатор на PH0 и PH1. HSEBYP после сброса равен нулю. */
static void HSE_START(void) {
  SET_BIT(RCC->CR, RCC_CR_HSEON);
  while (READ_BIT(RCC->CR, RCC_CR_HSERDY) == 0UL) {
  }
}
#endif

#if CLOCK_SOURCE == CLOCK_HSE
static void RCC_INIT_HSE(void) {
  HSE_START();
  MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_HSE);
  while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_HSE) {
  }
}
#endif

#if USE_PLL
/*-----------------------------------------------------------------------
 * Оба варианта PLL имеют одинаковую частоту на входе VCO.
 * HSI / PLLM = 16 / 16 = 1 МГц или HSE / PLLM = 25 / 25 = 1 МГц.
 * VCO = 1 * 336 = 336 МГц. PLLP даёт 336 / 4 = 84 МГц.
 * PLLQ даёт 336 / 7 = 48 МГц номинально. USB не включаем.
 *-----------------------------------------------------------------------*/
#define PLL_N                            (336UL)
#define PLL_P                            (4UL)       // Фактический делитель VCO
#define PLL_Q                            (7UL)

/* Поле PLLP кодирует делители /2, /4, /6, /8 значениями 0, 1, 2, 3. */
#define PLL_P_Encoding                   ((PLL_P / 2UL) - 1UL)

static void PLL_START_84MHz(uint32_t source, uint32_t divider_m) {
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
   * затем записываются параметры PLL и выбранный источник.
   */
  MODIFY_REG(RCC->PLLCFGR,
             RCC_PLLCFGR_PLLM | RCC_PLLCFGR_PLLN |
             RCC_PLLCFGR_PLLP | RCC_PLLCFGR_PLLQ |
             RCC_PLLCFGR_PLLSRC,
             (divider_m      << RCC_PLLCFGR_PLLM_Pos) |
             (PLL_N          << RCC_PLLCFGR_PLLN_Pos) |
             (PLL_P_Encoding << RCC_PLLCFGR_PLLP_Pos) |
             (PLL_Q          << RCC_PLLCFGR_PLLQ_Pos) |
             source);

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

}

#if CLOCK_SOURCE == CLOCK_HSI_PLL
static void RCC_INIT_HSI_PLL(void) {
  PLL_START_84MHz(RCC_PLLCFGR_PLLSRC_HSI, 16UL);
}
#else
static void RCC_INIT_HSE_PLL(void) {
  HSE_START();
  PLL_START_84MHz(RCC_PLLCFGR_PLLSRC_HSE, 25UL);
}
#endif
#endif

#if CLOCK_SOURCE == CLOCK_LSI
/* Внутренний RC-генератор около 32 кГц. В Ozone проверяем CSR.LSIRDY.
 * Флаг подтверждает запуск, но не измеряет частоту. */
static void RCC_INIT_LSI(void) {
  SET_BIT(RCC->CSR, RCC_CSR_LSION);
  while (READ_BIT(RCC->CSR, RCC_CSR_LSIRDY) == 0UL) {
  }
}
#elif CLOCK_SOURCE == CLOCK_LSE
/* Кварц 32768 Гц на PC14 и PC15. Сброс резервного домена не выполняем.
 * Предполагается кварцевый режим LSEBYP = 0. Настройки RTC сохраняем. */
static void RCC_INIT_LSE(void) {
  SET_BIT(RCC->APB1ENR, RCC_APB1ENR_PWREN);
  (void)READ_REG(RCC->APB1ENR);
  uint32_t saved_dbp = READ_BIT(PWR->CR, PWR_CR_DBP);

  SET_BIT(PWR->CR, PWR_CR_DBP);                            // Разрешение записи в резервный домен
  while (READ_BIT(PWR->CR, PWR_CR_DBP) == 0UL) {
  }
  SET_BIT(RCC->BDCR, RCC_BDCR_LSEON);
  while (READ_BIT(RCC->BDCR, RCC_BDCR_LSERDY) == 0UL) {    // Запуск кварца может занять секунды
  }
  MODIFY_REG(PWR->CR, PWR_CR_DBP, saved_dbp);              // Возврат прежней защиты записи
}
#endif

/*-----------------------------------------------------------------------
 * Выбор источника и делителя MCO1 выполняем заранее, пока PA8 ещё вход.
 * Для LSI оставляем PA8 в исходном состоянии.
 *-----------------------------------------------------------------------*/
static void RCC_INIT(void) {
  RCC_INIT_HSI();
#if CLOCK_SOURCE != CLOCK_LSI
  MODIFY_REG(RCC->CFGR, RCC_CFGR_MCO1 | RCC_CFGR_MCO1PRE,
             (MCO1_SOURCE  << RCC_CFGR_MCO1_Pos) |
             (MCO1_DIVIDER << RCC_CFGR_MCO1PRE_Pos));
#endif

#if CLOCK_SOURCE == CLOCK_HSI
  /* HSI уже выбран в начале функции. */
#elif CLOCK_SOURCE == CLOCK_HSE
  RCC_INIT_HSE();
#elif CLOCK_SOURCE == CLOCK_HSI_PLL
  RCC_INIT_HSI_PLL();
#elif CLOCK_SOURCE == CLOCK_HSE_PLL
  RCC_INIT_HSE_PLL();
#elif CLOCK_SOURCE == CLOCK_LSI
  RCC_INIT_LSI();
#elif CLOCK_SOURCE == CLOCK_LSE
  RCC_INIT_LSE();
#else
#error "Invalid CLOCK_SOURCE"
#endif
  SystemCoreClockUpdate();                                 // Пересчёт HCLK по регистрам RCC
}

#if CLOCK_SOURCE != CLOCK_LSI
/* Выводим стабильный сигнал на PA8 только после запуска генератора. */
static void PORTA_8_INIT_MCO(void) {
  SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOAEN);
  (void)READ_REG(RCC->AHB1ENR);

  MODIFY_REG(GPIOA->OTYPER, GPIO_OTYPER_OT8,
             Output_push_pull << GPIO_OTYPER_OT8_Pos);
  MODIFY_REG(GPIOA->OSPEEDR, GPIO_OSPEEDR_OSPEED8,
             Very_high_speed << GPIO_OSPEEDR_OSPEED8_Pos);
  MODIFY_REG(GPIOA->PUPDR, GPIO_PUPDR_PUPD8,
             No_pull_up_No_pull_down << GPIO_PUPDR_PUPD8_Pos);
  CLEAR_BIT(GPIOA->AFR[1], GPIO_AFRH_AFSEL8);                // AF0 на PA8 соответствует MCO1
  MODIFY_REG(GPIOA->MODER, GPIO_MODER_MODE8,
             Alternate_function_mode << GPIO_MODER_MODE8_Pos);
}
#endif

#if USE_LED
/*-----------------------------------------------------------------------
 * Инициализация GPIOC, вывод PC13
 *-----------------------------------------------------------------------*/
static void PORTC_13_INIT_Led(void) {
  SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOCEN);                 // Запуск тактирования порта C
  (void)READ_REG(RCC->AHB1ENR);                              // Обратное чтение после включения

  WRITE_REG(GPIOC->BSRR, GPIO_BSRR_BS13);                     // Начальный уровень PC13 = 1 (LED OFF)

  MODIFY_REG(GPIOC->OTYPER, GPIO_OTYPER_OT13,
             Output_push_pull << GPIO_OTYPER_OT13_Pos);        // Push-Pull

  MODIFY_REG(GPIOC->OSPEEDR, GPIO_OSPEEDR_OSPEED13,
             Low_speed << GPIO_OSPEEDR_OSPEED13_Pos);          // Low Speed с учётом ограничений PC13

  MODIFY_REG(GPIOC->PUPDR, GPIO_PUPDR_PUPD13,
             No_pull_up_No_pull_down << GPIO_PUPDR_PUPD13_Pos); // Без подтяжки

  /* MODER настраиваем последним, когда тип, скорость и уровень уже заданы. */
  MODIFY_REG(GPIOC->MODER, GPIO_MODER_MODE13,
             General_purpose_output_mode << GPIO_MODER_MODE13_Pos); // Выход
}

#if USE_SYSTICK
/*-----------------------------------------------------------------------
 * Инициализация SysTick: источник HCLK, период 1 мс
 *-----------------------------------------------------------------------*/
static void DELAY_INIT(void) {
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

#else
/* LSI и LSE. Ядро работает от HSI 16 МГц. Один проход цикла включает
 * также изменение счётчика и переход. Время задержки ориентировочное. */
static void DELAY_INIT(void) {
  CLEAR_REG(SysTick->CTRL);                                // SysTick выключен
}

static void Delay_ms(uint32_t ms) {
  while (ms != 0UL) {
    for (uint32_t i = 0UL; i < NOP_LOOPS_PER_MS; i++) {
      __NOP();
    }
    ms--;
  }
}
#endif
#endif

/*-----------------------------------------------------------------------
 * Главная функция программы
 *-----------------------------------------------------------------------*/
int main(void) {
  RCC_INIT();                                              // Тактирование ядра, шин и MCO1
#if USE_LED
  PORTC_13_INIT_Led();
#endif
#if CLOCK_SOURCE != CLOCK_LSI
  PORTA_8_INIT_MCO();                                       // Подключение MCO1 к PA8
#endif
#if USE_LED
  DELAY_INIT();
#endif

  while (1) {
#if USE_LED
    WRITE_REG(GPIOC->BSRR, GPIO_BSRR_BR13);                  // PC13 = 0, LED включён
    Delay_ms(LED_DELAY_MS);

    WRITE_REG(GPIOC->BSRR, GPIO_BSRR_BS13);                  // PC13 = 1, LED выключен
    Delay_ms(LED_DELAY_MS);
#else
    __NOP();                                               // Наблюдение LSE без переключения PC13
#endif
  }
}

/************************ End of file ************************/
