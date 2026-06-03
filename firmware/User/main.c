#include "py32f0xx_bsp_printf.h"

static void APP_GPIO_Config(void);

int main(void)
{
    HAL_Init();                                 
    APP_GPIO_Config();
    //BSP_USART_Config();

    printf("PY32F0xx Multi LED Toggle Demo - Reverse Order with Smooth Acceleration\r\nSystem Clock: %ld\r\n", SystemCoreClock);

    const uint32_t total_blink_ms = 10000;          // total 10 seconds
    const uint32_t normal_phase_ms = 7000;          // first 7 sec decremental
    const uint32_t high_speed_phase_ms = total_blink_ms - normal_phase_ms; // last 3 sec
    const uint32_t start_delay_ms = 300;
    const uint32_t min_delay_ms = 200;              // decrement stops at 200 ms
    const uint32_t delay_step_ms = 10;
    const uint32_t final_delay_ms = 50;            // final delay after smooth acceleration

    while (1)
    {
        // Reverse LED order
        uint16_t leds[] = {GPIO_PIN_2, GPIO_PIN_1, GPIO_PIN_0};

        for (int i = 0; i < 3; i++)
        {
            uint32_t elapsed = 0;
            uint32_t led_delay = start_delay_ms;

            // --- Phase 1: decremental delay (down to 200 ms) ---
            while (elapsed < normal_phase_ms)
            {
                HAL_GPIO_TogglePin(GPIOA, leds[i]);
                HAL_Delay(led_delay);
                elapsed += led_delay;
                if (led_delay > min_delay_ms)
                    led_delay -= delay_step_ms;
            }

            // --- Phase 2: smooth acceleration for last 3 sec ---
            elapsed = 0;
            uint32_t current_delay = min_delay_ms;
            while (elapsed < high_speed_phase_ms)
            {
                HAL_GPIO_TogglePin(GPIOA, leds[i]);

                // Calculate the smooth decrement step
                uint32_t remaining_time = high_speed_phase_ms - elapsed;
                if (current_delay > final_delay_ms)
                {
                    // Linear decrease of delay
                    uint32_t delay_diff = current_delay - final_delay_ms;
                    current_delay = final_delay_ms + (delay_diff * remaining_time / high_speed_phase_ms);
                }

                HAL_Delay(current_delay);
                elapsed += current_delay;
            }

            HAL_GPIO_WritePin(GPIOA, leds[i], GPIO_PIN_RESET); // ensure LED off
        }
    }
}

static void APP_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

void APP_ErrorHandler(void)
{
    while (1);
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
    while (1);
}
#endif