#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "stm32f4xx.h"
#define CLCD_COMMAND 	0x00
#define CLCD_DATA 		0x01

#define LCD_EN 0x04
#define LCD_RW 0x02
#define LCD_RS 0x01
#define LCD_CLEARDISPLAY 		0x01
#define LCD_RETURNHOME 			0x02
#define LCD_ENTRYMODESET 		0x04
#define LCD_DISPLAYCONTROL 	    0x08
#define LCD_CURSORSHIFT 		0x10
#define LCD_FUNCTIONSET 		0x20
#define LCD_SETCGRAMADDR 		0x40
#define LCD_SETDDRAMADDR	 	0x80
#define LCD_ENTRYRIGHT			0x00
#define LCD_ENTRYLEFT			0x02
#define LCD_ENTRYSHIFTINCREMENT 0x01
#define LCD_ENTRYSHIFTDECREMENT 0x00
#define LCD_DISPLAYON 			0x04
#define LCD_DISPLAYOFF 			0x00
#define LCD_CURSORON 			0x02
#define LCD_CURSOROFF 		 	0x00
#define LCD_BLINKON 	 		0x01
#define LCD_BLINKOFF 			0x00
#define LCD_DISPLAYMOVE 		0x08
#define LCD_CURSORMOVE 			0x00
#define LCD_MOVERIGHT 			0x04
#define LCD_MOVELEFT 			0x00
#define LCD_8BITMODE 			0x10
#define LCD_4BITMODE 			0x00
#define LCD_2LINE 				0x08
#define LCD_1LINE 				0x00
#define LCD_5x10DOTS 			0x04
#define LCD_5x8DOTS 			0x00
#define LCD_BACKLIGHT 			0x08
#define LCD_NOBACKLIGHT 		0x00
typedef struct
{
	volatile I2C_TypeDef* I2C;
	uint8_t ADDRESS;
	uint8_t COLUMS;
	uint8_t ROWS;
	uint8_t ENTRYMODE;
	uint8_t DISPLAYCTRL;
	uint8_t CURSORSHIFT;
	uint8_t FUNCTIONSET;
	uint8_t BACKLIGHT;
} CLCD_I2C_Name;

static void CLCD_Delay(uint16_t Time)
{
    for (volatile uint32_t i = 0; i < Time * 1000; i++);
}

static void CLCD_WriteI2C(CLCD_I2C_Name* LCD, uint8_t Data, uint8_t Mode)
{
    char Data_H;
    char Data_L;

    uint8_t Data_I2C[4];

    Data_H = Data & 0xF0;
    Data_L = (Data << 4) & 0xF0;

    if (LCD->BACKLIGHT)
    {
        Data_H |= LCD_BACKLIGHT;
        Data_L |= LCD_BACKLIGHT;
    }
    if (Mode == CLCD_DATA)
    {
        Data_H |= LCD_RS;
        Data_L |= LCD_RS;
    }
    else if (Mode == CLCD_COMMAND)
    {
        Data_H &= ~LCD_RS;
        Data_L &= ~LCD_RS;
    }
    Data_I2C[0] = Data_H | LCD_EN;
    Data_I2C[1] = Data_H;
    Data_I2C[2] = Data_L | LCD_EN;
    Data_I2C[3] = Data_L;

    // Transmit data using I2C registers
    LCD->I2C->CR1 |= I2C_CR1_START; // Generate START condition
    while (!(LCD->I2C->SR1 & I2C_SR1_SB)); // Wait for START condition to be sent

    LCD->I2C->DR = LCD->ADDRESS; // Send address
    while (!(LCD->I2C->SR1 & I2C_SR1_ADDR)); // Wait for address to be acknowledged
    (void)LCD->I2C->SR2; // Clear ADDR flag

    for (uint8_t i = 0; i < sizeof(Data_I2C); i++)
    {
        LCD->I2C->DR = Data_I2C[i]; // Transmit data byte
        while (!(LCD->I2C->SR1 & I2C_SR1_TXE)); // Wait for data to be transmitted
    }

    LCD->I2C->CR1 |= I2C_CR1_STOP; // Generate STOP condition
}
void CLCD_I2C_Init(CLCD_I2C_Name* LCD, volatile I2C_TypeDef* I2C, uint8_t Address, uint8_t Colums, uint8_t Rows)
{
    LCD->I2C = I2C;
    LCD->ADDRESS = Address;
    LCD->COLUMS = Colums;
    LCD->ROWS = Rows;
    LCD->FUNCTIONSET = LCD_FUNCTIONSET | LCD_4BITMODE | LCD_2LINE | LCD_5x8DOTS;
    LCD->ENTRYMODE = LCD_ENTRYMODESET | LCD_ENTRYLEFT | LCD_ENTRYSHIFTDECREMENT;
    LCD->DISPLAYCTRL = LCD_DISPLAYCONTROL | LCD_DISPLAYON | LCD_CURSOROFF | LCD_BLINKOFF;
    LCD->CURSORSHIFT = LCD_CURSORSHIFT | LCD_CURSORMOVE | LCD_MOVERIGHT;
    LCD->BACKLIGHT = LCD_BACKLIGHT;
    CLCD_Delay(50);
    CLCD_WriteI2C(LCD, 0x33, CLCD_COMMAND);
    CLCD_Delay(50);
    CLCD_WriteI2C(LCD, 0x33, CLCD_COMMAND);
    CLCD_Delay(50);
    CLCD_WriteI2C(LCD, 0x32, CLCD_COMMAND);
    CLCD_Delay(50);
    CLCD_WriteI2C(LCD, 0x20, CLCD_COMMAND);
    CLCD_Delay(50);
    CLCD_WriteI2C(LCD, LCD->FUNCTIONSET, CLCD_COMMAND);
    CLCD_Delay(50);
    CLCD_WriteI2C(LCD, LCD_CLEARDISPLAY, CLCD_COMMAND);
    CLCD_Delay(50);
    CLCD_WriteI2C(LCD, LCD->ENTRYMODE, CLCD_COMMAND);
    CLCD_Delay(50);
    CLCD_WriteI2C(LCD, LCD->DISPLAYCTRL, CLCD_COMMAND);
    CLCD_Delay(50);
    CLCD_WriteI2C(LCD, LCD->CURSORSHIFT, CLCD_COMMAND);
    CLCD_Delay(50);
    CLCD_WriteI2C(LCD, LCD_RETURNHOME, CLCD_COMMAND);
    CLCD_Delay(50);
}

void CLCD_I2C_SetCursor(CLCD_I2C_Name* LCD, uint8_t Xpos, uint8_t Ypos)
{
    uint8_t DRAM_ADDRESS = 0x00;
    if (Xpos >= LCD->COLUMS)
    {
        Xpos = LCD->COLUMS - 1;
    }
    if (Ypos >= LCD->ROWS)
    {
        Ypos = LCD->ROWS - 1;
    }
    if (Ypos == 0)
    {
        DRAM_ADDRESS = 0x00 + Xpos;
    }
    else if (Ypos == 1)
    {
        DRAM_ADDRESS = 0x40 + Xpos;
    }
    else if (Ypos == 2)
    {
        DRAM_ADDRESS = 0x14 + Xpos;
    }
    else if (Ypos == 3)
    {
        DRAM_ADDRESS = 0x54 + Xpos;
    }
    CLCD_WriteI2C(LCD, LCD_SETDDRAMADDR | DRAM_ADDRESS, CLCD_COMMAND);
}

void CLCD_I2C_WriteChar(CLCD_I2C_Name* LCD, char character)
{
    CLCD_WriteI2C(LCD, character, CLCD_DATA);
}

void CLCD_I2C_WriteString(CLCD_I2C_Name* LCD, char *String)
{
    while (*String)
        CLCD_I2C_WriteChar(LCD, *String++);
}

void CLCD_I2C_Clear(CLCD_I2C_Name* LCD)
{
    CLCD_WriteI2C(LCD, LCD_CLEARDISPLAY, CLCD_COMMAND);
    CLCD_Delay(5);
}

void CLCD_I2C_ReturnHome(CLCD_I2C_Name* LCD)
{
    CLCD_WriteI2C(LCD, LCD_RETURNHOME, CLCD_COMMAND);
    CLCD_Delay(5);
}

#define GREEN_LED  5
#define RED_LED 4

#define LED_DELAY_MS 1000
#define LCD_I2C_ADDRESS (0x27 << 1)

uint8_t Current_state = 0;
uint8_t Reset = 0;

void SystemClock_Config(void);
void GPIO_Init(void);
void TIM2_Init(void);
void TIM3_Init(void);
void I2C1_Init(void);

float HCSR04_GetDistance(void);

void delay_ms(uint32_t ms) {
    SysTick->LOAD = (SystemCoreClock / 1000) - 1;
    SysTick->VAL = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk |
                    SysTick_CTRL_ENABLE_Msk;

    for (uint32_t i = 0; i < ms; i++) {

        while (!(SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk));
    }


    SysTick->CTRL = 0;
}

void delay_us(uint32_t us) {
    // Cau hinh SysTick
    SysTick->LOAD = (SystemCoreClock / 1000000) - 1;
    SysTick->VAL = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk |
                    SysTick_CTRL_ENABLE_Msk;

    for (uint32_t i = 0; i < us; i++) {
        while (!(SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk));
    }
    SysTick->CTRL = 0;
}

void LED(float distance) {
    if (Current_state != 1) {
    	GPIOA->ODR &= ~(1 << GREEN_LED);
    	return;
    }

	if(distance > 50.0f || distance <= 0){
			GPIOA->ODR &= ~(1 << RED_LED);
	}
	else{
		float frequency = 2.0f + (8.0f * (100.0f - distance) / 100.0f);
		float delay = 1000.0f / (2.0f * frequency);

		GPIOA->ODR |= (1 << RED_LED);
		delay_ms((uint32_t)delay);

		GPIOA->ODR &= ~(1 << RED_LED);
		delay_ms((uint32_t)delay);
	}

}

void SystemClock_Config(void) {
	RCC->CR |= 0x00000001;
    while (!(RCC->CR & RCC_CR_HSIRDY));
    RCC->CFGR &= ~0x00000003;
    RCC->CFGR |= 0x00000001;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI);
    FLASH->ACR &= ~FLASH_ACR_LATENCY;
    FLASH->ACR |= FLASH_ACR_LATENCY_0WS;
}


void GPIO_Init(void) {

	RCC->AHB1ENR |= 0x00000001;

	GPIOA->MODER &= ~(GPIO_MODER_MODER4 | GPIO_MODER_MODER5 | GPIO_MODER_MODER6 | GPIO_MODER_MODER7);
	GPIOA->MODER |= (GPIO_MODER_MODER4_0 | GPIO_MODER_MODER5_0 | GPIO_MODER_MODER6_0);

	GPIOA->OTYPER &= ~(GPIO_OTYPER_OT4 | GPIO_OTYPER_OT5 | GPIO_OTYPER_OT6);
	GPIOA->OSPEEDR |= (GPIO_OSPEEDER_OSPEEDR4 | GPIO_OSPEEDER_OSPEEDR5 | GPIO_OSPEEDER_OSPEEDR6);
	GPIOA->PUPDR &= ~(GPIO_PUPDR_PUPDR4 | GPIO_PUPDR_PUPDR5 | GPIO_PUPDR_PUPDR6);

	GPIOA->MODER &= ~GPIO_MODER_MODER7;
	GPIOA->PUPDR &= ~GPIO_PUPDR_PUPDR7;

	GPIOA->MODER &= ~(GPIO_MODER_MODER0 | GPIO_MODER_MODER1);
	GPIOA->PUPDR |= (GPIO_PUPDR_PUPDR0_0 | GPIO_PUPDR_PUPDR1_0);

	RCC->APB2ENR |= 0x00004000;

	SYSCFG->EXTICR[0] &= ~SYSCFG_EXTICR1_EXTI1;
	SYSCFG->EXTICR[0] |= SYSCFG_EXTICR1_EXTI1_PA;

	EXTI->IMR |= EXTI_IMR_MR1;
	EXTI->RTSR |= EXTI_RTSR_TR1;

	NVIC_EnableIRQ(EXTI1_IRQn);
	NVIC_SetPriority(EXTI1_IRQn, 1);

    SYSCFG->EXTICR[0] &= ~SYSCFG_EXTICR1_EXTI0;
    SYSCFG->EXTICR[0] |= SYSCFG_EXTICR1_EXTI0_PA;

    EXTI->IMR |= EXTI_IMR_MR0;
    EXTI->RTSR |= EXTI_RTSR_TR0;

    NVIC_EnableIRQ(EXTI0_IRQn);
    NVIC_SetPriority(EXTI0_IRQn, 2);
}

void TIM2_Init(void) {
	RCC->APB1ENR |= 0x00000001;
    TIM2->PSC = 16000 - 1;
    TIM2->ARR = LED_DELAY_MS - 1;
    TIM2->DIER |= TIM_DIER_UIE;
    TIM2->CR1 |= TIM_CR1_CEN;
    NVIC_EnableIRQ(TIM2_IRQn);
    NVIC_SetPriority(TIM2_IRQn, 1);
}
void TIM3_Init(void) {
	RCC->APB1ENR |= 0x02;

    TIM3->PSC = 16 - 1;
    TIM3->ARR = 0xFFFFFFFF;
    TIM3->CR1 |= TIM_CR1_CEN;
}

void I2C1_Init(void) {
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;

    GPIOB->MODER &= ~(GPIO_MODER_MODER8 | GPIO_MODER_MODER9);
    GPIOB->MODER |= GPIO_MODER_MODER8_1 | GPIO_MODER_MODER9_1;
    GPIOB->OTYPER |= GPIO_OTYPER_OT8 | GPIO_OTYPER_OT9;
    GPIOB->PUPDR |= GPIO_PUPDR_PUPD8_0 | GPIO_PUPDR_PUPD9_0;
    GPIOB->AFR[1] |= (4 << GPIO_AFRH_AFSEL8_Pos) | (4 << GPIO_AFRH_AFSEL9_Pos);

    I2C1->CR1 |= I2C_CR1_SWRST;
    I2C1->CR1 &= ~I2C_CR1_SWRST;

    I2C1->CR2 = 16;
    I2C1->CCR = 80;
    I2C1->TRISE = 17;
    I2C1->CR1 |= I2C_CR1_PE;
}
void TIM2_IRQHandler(void) {
    if (TIM2->SR & TIM_SR_UIF) {
        TIM2->SR &= ~TIM_SR_UIF;
        if (Current_state) {
            GPIOA->ODR ^= (1 << GREEN_LED);
        }
    }
}

void EXTI0_IRQHandler(void) {
    if (EXTI->PR & EXTI_PR_PR0) {
        EXTI->PR |= EXTI_PR_PR0;
        Current_state = !Current_state;
    }
}
void EXTI1_IRQHandler(void) {
    if (EXTI->PR & EXTI_PR_PR1) {
        EXTI->PR |= EXTI_PR_PR1;

        // Gán cờ RESET
        Reset = 1;
    }
}
float Sensor(void) {
	uint32_t start_time, end_time;
	float sum = 0.0f;
		GPIOA->ODR |= GPIO_ODR_OD6; // Set TRIG
		delay_us(10);
		GPIOA->ODR &= ~GPIO_ODR_OD6; // Reset TRIG

		while (!(GPIOA->IDR & GPIO_IDR_ID7));
		start_time = TIM3->CNT;

		while (GPIOA->IDR & GPIO_IDR_ID7);
		end_time = TIM3->CNT;

		uint32_t echo_time;
		if (end_time < start_time) {
			echo_time = (0xFFFFFFFF - start_time) + end_time; // Xử lý tràn số
		} else {
			echo_time = end_time - start_time;
		}

		sum += (echo_time * 0.0343f) / 2.0f;
		delay_ms(50);


	return sum;
}
int main(void) {
    SystemClock_Config();
    GPIO_Init();
    TIM2_Init();
    TIM3_Init();
    I2C1_Init();
    CLCD_I2C_Name lcd;
	CLCD_I2C_Init(&lcd, I2C1, LCD_I2C_ADDRESS, 16, 2);
	CLCD_I2C_SetCursor(&lcd, 0, 0);
	delay_ms(1000);
	CLCD_I2C_Clear(&lcd);
	Current_state= 0;
    while (1) {
    	char buffer[24], vatcan[10];
    	float distance = 0;
    	if(Reset)
    	{
    		CLCD_I2C_Clear(&lcd);
    		delay_ms(1000);
    		NVIC_SystemReset();
    	}
		if(Current_state){
			CLCD_I2C_SetCursor(&lcd, 0, 0);
			CLCD_I2C_WriteString(&lcd, "TrangThai:1");
			distance = Sensor();
			if(distance <= 0 || distance >=50){

				CLCD_I2C_SetCursor(&lcd, 0, 1);
				sprintf(vatcan,"0                ");
				CLCD_I2C_WriteString(&lcd, vatcan);

				sprintf(buffer,"");
			}
			else{

				CLCD_I2C_SetCursor(&lcd, 0, 1);
				sprintf(vatcan,"1 ");
				CLCD_I2C_WriteString(&lcd, vatcan);
				sprintf(buffer, " %d cm  ", (uint8_t)distance);
			}
		}
		else{

			CLCD_I2C_SetCursor(&lcd, 0, 0);
			CLCD_I2C_WriteString(&lcd, "TrangThai:0");

			CLCD_I2C_SetCursor(&lcd, 0, 1);
			sprintf(vatcan,"0               ");
			CLCD_I2C_WriteString(&lcd, vatcan);

			sprintf(buffer, " ");
		}
		CLCD_I2C_SetCursor(&lcd, 1, 1);
		CLCD_I2C_WriteString(&lcd, buffer);
		LED(distance);
		delay_ms(100);
    }
}
