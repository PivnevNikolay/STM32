## 1. Инструменты разработки

| Компонент | Выбранный вариант |
|:----------|:------------------|
| Микроконтроллер | STM32F401RCT6 |
| Архитектура | ARM Cortex-M4F |
| IDE | SEGGER Embedded Studio for ARM 7.32a |
| Отладчик | SEGGER Ozone V3.38c |
| Интерфейс отладки | SWD |
| Язык программирования | C |
| Уровень программирования | CMSIS, непосредственная работа с регистрами |
| HAL / LL | Не используем |
| Работа с битами | Макросы из файла `def.txt` |

Использую программатор отладчик [OB-ARM SZFYDOSH](https://aliexpress.ru/item/1005005075938365.html?spm=a2g2w.orderdetail.0.0.145b4aa6LaNEHJ&sku_id=12000034785341692&_ga=2.254358216.1593169754.1751186889-1919995776.1746796316)  

## 2. STM32F401RCT6

Микроконтроллер [STM32F401RCT6](https://www.st.com/en/microcontrollers-microprocessors/stm32f401rc.html) семейства STM32F401xB/STM32F401xC построен на базе высокопроизводительного 32-битного RISC-ядра Arm® Cortex®-M4, работающего на частоте до 84 МГц. Ядро содержит аппаратный блок вычислений с плавающей точкой одинарной точности (FPU), поддерживающий соответствующие инструкции и типы данных Arm, набор инструкций цифровой обработки сигналов (DSP) и блок защиты памяти (MPU), повышающий безопасность приложений.

| Характеристика | Значение |
|:---------------|:---------|
| Микроконтроллер | STM32F401RC |
| Архитектура | ARM Cortex-M4F |
| Разрядность ядра | 32 бита |
| Максимальная частота CPU | 84 МГц |
| FPU | Аппаратная, одинарная точность |
| DSP-инструкции | Есть |
| Внутренний генератор HSI | 16 МГц |
| Внутренний генератор LSI | Номинально 32 кГц |
| Flash | 256 Кбайт |
| SRAM | 64 Кбайт |
| АЦП | 12 бит |
| DMA | DMA1 и DMA2 |
| 32-битные таймеры | TIM2, TIM5 |
| Таймер управления двигателем | TIM1 |
| USB | USB OTG FS |
| CAN | Отсутствует |
| ЦАП | Отсутствует |
| Корпус | LQFP64 |
| Напряжение питания | 1,7–3,6 В с учётом условий эксплуатации |

### 2.1. Отладочная плата STM32F401 V3.0 Huaxingfu

![STM32F401RCT6](https://github.com/PivnevNikolay/STM32/blob/main/Segger_Embedded_Studio_for_STM32F401R/photo/123.jpg "STM32F401RCT6")  
Отладочная плата: [Набор плат разработки STM32F401 V3.0 Huaxingfu](https://aliexpress.ru/item/1005008563118424.html?spm=a2g2w.orderdetail.0.0.7a604aa6pOZYNH&sku_id=12000045732693571&_ga=2.248575873.787013516.1783956761-2069102067.1781525207)  

## 3. Документация

| Документ | Назначение |
|:---------|:-----------|
| [DS9716 — Datasheet](https://www.st.com/resource/en/datasheet/stm32f401rc.pdf) | Распиновка, электрические характеристики |
| [RM0368 — Reference Manual](https://www.st.com/resource/en/reference_manual/rm0368-stm32f401xbc-and-stm32f401xde-advanced-armbased-32bit-mcus-stmicroelectronics.pdf) | Описание периферии и регистров |
| [PM0214 — Programming Manual](https://www.st.com/resource/en/programming_manual/pm0214-stm32-cortexm4-mcus-and-mpus-programming-manual-stmicroelectronics.pdf) | Ядро Cortex-M4, NVIC, SysTick, FPU |
| [ES0222 — Errata Sheet](https://www.st.com/resource/en/errata_sheet/es0222-stm32f401xb-and-stm32f401xc-device-errata-stmicroelectronics.pdf) | Известные аппаратные ограничения и ошибки микроконтроллера |

[Официальная страница документации STM32F401](https://www.st.com/en/microcontrollers-microprocessors/stm32f401/documentation.html).

## 4. Макросы для работы с регистрами

| Макрос | Назначение |
|:-------|:-----------|
| `SET_BIT(REG, BIT)` | Установка битов |
| `CLEAR_BIT(REG, BIT)` | Сброс битов |
| `READ_BIT(REG, BIT)` | Чтение отдельных битов по маске |
| `CLEAR_REG(REG)` | Обнуление регистра |
| `WRITE_REG(REG, VAL)` | Запись значения в регистр |
| `READ_REG(REG)` | Чтение регистра |
| `MODIFY_REG(REG, CLR, SET)` | Изменение отдельных битовых полей: сброс битов по маске CLR и установка битов по маске SET |

При работе с CMSIS будем использовать следующие основные заголовочные файлы:

- `stm32f4xx.h`
- `stm32f401xc.h`
- `core_cm4.h`
- `system_stm32f4xx.h`

## 5. Установка тёмной темы Embedded Studio IDE

Для включения тёмной темы необходимо перейти в `Tools → Options → Environment → User Interface → Theme` и выбрать `Dark`.
