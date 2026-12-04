#include "main.h"
#include <stdio.h>

/* ADC Handle */
ADC_HandleTypeDef hadc1;

/* Variables */
uint32_t adc_value = 0;
float temperature = 0.0f;
uint8_t motor_fault = 0;
char lcd_buffer[17];

/* Button PA1 */
#define BUTTON_PORT GPIOA
#define BUTTON_PIN  GPIO_PIN_1

/* LCD Pins */
#define LCD_PORT_A GPIOA
#define LCD_PORT_B GPIOB

#define LCD_RS GPIO_PIN_12
#define LCD_EN GPIO_PIN_13

#define LCD_D4 GPIO_PIN_14
#define LCD_D5 GPIO_PIN_15

#define LCD_D6 GPIO_PIN_8
#define LCD_D7 GPIO_PIN_9

/* Function Declarations */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);

void LCD_Enable(void);
void LCD_Send4Bit(uint8_t data);
void LCD_Command(uint8_t cmd);
void LCD_Data(uint8_t data);
void LCD_Init(void);
void LCD_String(char *str);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Clear(void);

void Motor_ON(void);
void Motor_OFF(void);

float Read_Temperature(void);
void Display_Temperature(void);

/* LCD Enable Pulse */
void LCD_Enable(void)
{
    HAL_GPIO_WritePin(LCD_PORT_B, LCD_EN, GPIO_PIN_SET);
    HAL_Delay(1);

    HAL_GPIO_WritePin(LCD_PORT_B, LCD_EN, GPIO_PIN_RESET);
    HAL_Delay(1);
}

/* LCD 4 Bit Data */
void LCD_Send4Bit(uint8_t data)
{
    HAL_GPIO_WritePin(LCD_PORT_B, LCD_D4,
        (data & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);

    HAL_GPIO_WritePin(LCD_PORT_B, LCD_D5,
        (data & 0x02) ? GPIO_PIN_SET : GPIO_PIN_RESET);

    HAL_GPIO_WritePin(LCD_PORT_A, LCD_D6,
        (data & 0x04) ? GPIO_PIN_SET : GPIO_PIN_RESET);

    HAL_GPIO_WritePin(LCD_PORT_A, LCD_D7,
        (data & 0x08) ? GPIO_PIN_SET : GPIO_PIN_RESET);

    LCD_Enable();
}

/* LCD Command */
void LCD_Command(uint8_t cmd)
{
    HAL_GPIO_WritePin(LCD_PORT_B, LCD_RS, GPIO_PIN_RESET);

    LCD_Send4Bit(cmd >> 4);
    LCD_Send4Bit(cmd & 0x0F);

    HAL_Delay(2);
}

/* LCD Data */
void LCD_Data(uint8_t data)
{
    HAL_GPIO_WritePin(LCD_PORT_B, LCD_RS, GPIO_PIN_SET);

    LCD_Send4Bit(data >> 4);
    LCD_Send4Bit(data & 0x0F);

    HAL_Delay(2);
}

/* LCD Initialize */
void LCD_Init(void)
{
    HAL_Delay(50);

    HAL_GPIO_WritePin(LCD_PORT_B, LCD_RS, GPIO_PIN_RESET);

    LCD_Send4Bit(0x03);
    HAL_Delay(5);

    LCD_Send4Bit(0x03);
    HAL_Delay(1);

    LCD_Send4Bit(0x03);
    LCD_Send4Bit(0x02);

    LCD_Command(0x28);
    LCD_Command(0x0C);
    LCD_Command(0x06);
    LCD_Command(0x01);

    HAL_Delay(5);
}

/* LCD String */
void LCD_String(char *str)
{
    while (*str)
    {
        LCD_Data(*str++);
    }
}

/* LCD Cursor */
void LCD_SetCursor(uint8_t row, uint8_t col)
{
    if (row == 0)
        LCD_Command(0x80 + col);
    else
        LCD_Command(0xC0 + col);
}

/* LCD Clear */
void LCD_Clear(void)
{
    LCD_Command(0x01);
    HAL_Delay(2);
}

/* Motor ON */
void Motor_ON(void)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_SET);
}

/* Motor OFF */
void Motor_OFF(void)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
}

/* Read LM35 Temperature */
float Read_Temperature(void)
{
    HAL_ADC_Start(&hadc1);

    if (HAL_ADC_PollForConversion(&hadc1, 100) != HAL_OK)
    {
        HAL_ADC_Stop(&hadc1);
        return temperature;
    }

    adc_value = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);

    float voltage = (adc_value * 3.3f) / 4095.0f;
    return voltage * 100.0f;
}

/* Display Temperature */
void Display_Temperature(void)
{
    int temp = (int)temperature;

    LCD_SetCursor(1, 0);

    LCD_Data('T');
    LCD_Data('E');
    LCD_Data('M');
    LCD_Data('P');
    LCD_Data(':');
    LCD_Data(' ');

    if (temp >= 100)
    {
        LCD_Data('1');
        temp -= 100;
    }
    else
    {
        LCD_Data(' ');
    }

    LCD_Data('0' + (temp / 10));
    LCD_Data('0' + (temp % 10));

    LCD_Data(' ');
    LCD_Data('C');
    LCD_Data(' ');
    LCD_Data(' ');
}

/* MAIN FUNCTION */
int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_ADC1_Init();

    HAL_ADCEx_Calibration_Start(&hadc1);

    LCD_Init();
    Motor_OFF();
    LCD_Clear();

    LCD_SetCursor(0, 0);
    LCD_String("INDUSTRIAL SYS");

    LCD_SetCursor(1, 0);
    LCD_String("INITIALIZING");

    HAL_Delay(2000);
    LCD_Clear();

    while (1)
    {
        temperature = Read_Temperature();

        /* Temperature Protection Trigger */
        if (temperature >= 50.0f)
        {
            motor_fault = 1;
        }

        /* Fault Condition */
        if (motor_fault == 1)
        {
            Motor_OFF();

            // FIXED: Set Buzzer ON (HIGH) during fault
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, GPIO_PIN_SET);
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);

            LCD_SetCursor(0, 0);
            LCD_String("MOTOR FAULT    ");
            Display_Temperature();

            /* Reset Button PA1 */
            if (HAL_GPIO_ReadPin(BUTTON_PORT, BUTTON_PIN) == GPIO_PIN_RESET)
            {
                HAL_Delay(50); // Debounce
                if (HAL_GPIO_ReadPin(BUTTON_PORT, BUTTON_PIN) == GPIO_PIN_RESET)
                {
                    if (temperature < 45.0f)
                    {
                        motor_fault = 0;
                        LCD_Clear();
                    }
                }
            }
        }
        /* Normal Condition */
        else
        {
            Motor_ON();

            if (temperature >= 40.0f)
            {
                // FIXED: Set Buzzer ON (HIGH) during warning
                HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, GPIO_PIN_SET);
                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);

                LCD_SetCursor(0, 0);
                LCD_String("HIGH TEMP WARN ");
            }
            else
            {
                // FIXED: Set Buzzer OFF (LOW) during normal state
                HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, GPIO_PIN_RESET);
                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);

                LCD_SetCursor(0, 0);
                LCD_String("SYSTEM NORMAL  ");
            }

            Display_Temperature();
        }

        HAL_Delay(500);
    }
}

/* ADC1 Configuration */
static void MX_ADC1_Init(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    __HAL_RCC_ADC1_CLK_ENABLE();

    hadc1.Instance = ADC1;
    hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion = 1;

    HAL_ADC_Init(&hadc1);

    sConfig.Channel = ADC_CHANNEL_0;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;

    HAL_ADC_ConfigChannel(&hadc1, &sConfig);
}

/* GPIO Configuration */
static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    /* PA1 Push Button */
    GPIO_InitStruct.Pin = BUTTON_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(BUTTON_PORT, &GPIO_InitStruct);

    /* PA0 LM35 ADC */
    GPIO_InitStruct.Pin = GPIO_PIN_0;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* FIXED: Added GPIO_PIN_2 (Buzzer) to the output initialization alongside PA8, PA9, PA10 */
    GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* PB0, PB1, PB10, PB12, PB13, PB14, PB15 Outputs */
    GPIO_InitStruct.Pin =
        GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_10 |
        GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* PC13 LED */
    GPIO_InitStruct.Pin = GPIO_PIN_13;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
}

/* Clock Configuration */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
    HAL_RCC_OscConfig(&RCC_OscInitStruct);

    RCC_ClkInitStruct.ClockType =
        RCC_CLOCKTYPE_HCLK |
        RCC_CLOCKTYPE_SYSCLK |
        RCC_CLOCKTYPE_PCLK1 |
        RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0);
}
