#include <stdint.h>
#include <string.h>
#include <stdlib.h>


#define RCC_BASE        0x40021000
#define RCC_CR          *(volatile uint32_t*)(RCC_BASE + 0x00)
#define RCC_CFGR        *(volatile uint32_t*)(RCC_BASE + 0x04)
#define RCC_APB2ENR     *(volatile uint32_t*)(RCC_BASE + 0x18)
#define RCC_APB1ENR     *(volatile uint32_t*)(RCC_BASE + 0x1C)


#define FLASH_BASE      0x40022000
#define FLASH_ACR       *(volatile uint32_t*)(FLASH_BASE + 0x00)


#define GPIOA_BASE      0x40010800
#define GPIOB_BASE      0x40010C00


typedef struct {
    volatile uint32_t CRL;
    volatile uint32_t CRH;
    volatile uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
    volatile uint32_t BRR;
    volatile uint32_t LCKR;
} GPIO_TypeDef;

#define GPIOA ((GPIO_TypeDef*)GPIOA_BASE)
#define GPIOB ((GPIO_TypeDef*)GPIOB_BASE)


#define GPIO_PIN_0   ((uint16_t)0x0001)
#define GPIO_PIN_1   ((uint16_t)0x0002)
#define GPIO_PIN_2   ((uint16_t)0x0004)
#define GPIO_PIN_3   ((uint16_t)0x0008)
#define GPIO_PIN_4   ((uint16_t)0x0010)
#define GPIO_PIN_5   ((uint16_t)0x0020)
#define GPIO_PIN_6   ((uint16_t)0x0040)
#define GPIO_PIN_7   ((uint16_t)0x0080)
#define GPIO_PIN_8   ((uint16_t)0x0100)
#define GPIO_PIN_9   ((uint16_t)0x0200)
#define GPIO_PIN_10  ((uint16_t)0x0400)
#define GPIO_PIN_11  ((uint16_t)0x0800)
#define GPIO_PIN_12  ((uint16_t)0x1000)
#define GPIO_PIN_13  ((uint16_t)0x2000)
#define GPIO_PIN_14  ((uint16_t)0x4000)
#define GPIO_PIN_15  ((uint16_t)0x8000)


#define ADC1_BASE       0x40012400
#define ADC_SR          *(volatile uint32_t*)(ADC1_BASE + 0x00)
#define ADC_CR1         *(volatile uint32_t*)(ADC1_BASE + 0x04)
#define ADC_CR2         *(volatile uint32_t*)(ADC1_BASE + 0x08)
#define ADC_SMPR1       *(volatile uint32_t*)(ADC1_BASE + 0x0C)
#define ADC_SMPR2       *(volatile uint32_t*)(ADC1_BASE + 0x10)
#define ADC_SQR1        *(volatile uint32_t*)(ADC1_BASE + 0x2C)
#define ADC_SQR3        *(volatile uint32_t*)(ADC1_BASE + 0x34)
#define ADC_DR          *(volatile uint32_t*)(ADC1_BASE + 0x4C)


#define TIM2_BASE       0x40000000
#define TIM2_CR1        *(volatile uint32_t*)(TIM2_BASE + 0x00)
#define TIM2_DIER       *(volatile uint32_t*)(TIM2_BASE + 0x0C)
#define TIM2_SR         *(volatile uint32_t*)(TIM2_BASE + 0x10)
#define TIM2_EGR        *(volatile uint32_t*)(TIM2_BASE + 0x14)
#define TIM2_CNT        *(volatile uint32_t*)(TIM2_BASE + 0x24)
#define TIM2_PSC        *(volatile uint32_t*)(TIM2_BASE + 0x28)
#define TIM2_ARR        *(volatile uint32_t*)(TIM2_BASE + 0x2C)


#define SYSTICK_LOAD    *(volatile uint32_t*)0xE000E014
#define SYSTICK_VAL     *(volatile uint32_t*)0xE000E018
#define SYSTICK_CTRL    *(volatile uint32_t*)0xE000E010


#define NVIC_ISER0      *(volatile uint32_t*)0xE000E100
#define NVIC_IPR8       *(volatile uint32_t*)0xE000E420

#define ROWS 8
#define COLS 8

#define ROW_ACTIVE_LEVEL 0
#define ROW_INACTIVE_LEVEL 1
#define COL_ACTIVE_LEVEL 1
#define COL_INACTIVE_LEVEL 0

#define MOVE_INTERVAL_MS 200
#define SCAN_INTERVAL_US 2000

GPIO_TypeDef* ROW_PORTS[ROWS] = {GPIOA, GPIOA, GPIOA, GPIOA, GPIOA, GPIOA, GPIOA, GPIOA};
uint16_t ROW_PINS[ROWS] = {GPIO_PIN_9, GPIO_PIN_10, GPIO_PIN_5, GPIO_PIN_4,
                           GPIO_PIN_7, GPIO_PIN_6, GPIO_PIN_3, GPIO_PIN_2};

GPIO_TypeDef* COL_PORTS[COLS] = {GPIOA, GPIOB, GPIOB, GPIOA, GPIOB, GPIOB, GPIOB, GPIOB};
uint16_t COL_PINS[COLS] = {GPIO_PIN_1, GPIO_PIN_10, GPIO_PIN_11, GPIO_PIN_0,
                           GPIO_PIN_9, GPIO_PIN_13, GPIO_PIN_8, GPIO_PIN_14};

uint8_t framebuf[ROWS];

typedef struct {
    uint8_t x, y;
} Point;

#define MAX_SNAKE (ROWS*COLS)
Point snake[MAX_SNAKE];
int snake_len = 0;
int dir_x = 1, dir_y = 0;
Point food;
uint32_t last_move_tick = 0;


void SystemClock_Config(void);
void MX_GPIO_Init(void);
void MX_ADC1_Init(void);
void MX_TIM2_Init(void);
void set_pixel(int x, int y, int on);
void clear_frame(void);
void draw_snake_to_buf(void);
void spawn_food(void);
int point_equals(Point a, Point b);
void move_snake(void);
void read_joystick_and_update_direction(void);
int read_axis_x(void);
int read_axis_y(void);

volatile uint32_t systick_count = 0;
volatile int scan_row = 0;


void SysTick_Init(void) {
    SYSTICK_LOAD = 72000 - 1;  
    SYSTICK_VAL = 0;
    SYSTICK_CTRL = 0x07;  
}

uint32_t ms_now(void) { 
    return systick_count; 
}

void delay_ms(uint32_t ms) {
    uint32_t start = systick_count;
    while ((systick_count - start) < ms);
}


void GPIO_WritePin(GPIO_TypeDef* port, uint16_t pin, uint8_t level) {
    if (level) {
        port->BSRR = pin;
    } else {
        port->BRR = pin;
    }
}

uint8_t GPIO_ReadPin(GPIO_TypeDef* port, uint16_t pin) {
    return (port->IDR & pin) ? 1 : 0;
}

void scan_show_row(int row, uint8_t cols_bits) {
    for (int r = 0; r < ROWS; r++) {
        GPIO_WritePin(ROW_PORTS[r], ROW_PINS[r], ROW_INACTIVE_LEVEL);
    }
    for (int c = 0; c < COLS; c++) {
        if (cols_bits & (1 << c)) {
            GPIO_WritePin(COL_PORTS[c], COL_PINS[c], COL_ACTIVE_LEVEL);
        } else {
            GPIO_WritePin(COL_PORTS[c], COL_PINS[c], COL_INACTIVE_LEVEL);
        }
    }
    GPIO_WritePin(ROW_PORTS[row], ROW_PINS[row], ROW_ACTIVE_LEVEL);
}

void set_pixel(int x, int y, int on) {
    if (x >= COLS || y >= ROWS) return;
    if (on) framebuf[y] |= (1 << x);
    else framebuf[y] &= ~(1 << x);
}

void clear_frame(void) { 
    memset(framebuf, 0, sizeof(framebuf)); 
}

void init_game(void) {
    clear_frame();
    snake_len = 3;
    snake[0].x = 3; snake[0].y = 4;
    snake[1].x = 2; snake[1].y = 4;
    snake[2].x = 1; snake[2].y = 4;
    dir_x = 1; dir_y = 0;
    spawn_food();
    last_move_tick = ms_now();
}

void draw_snake_to_buf(void) {
    clear_frame();
    for (int i = 0; i < snake_len; i++) set_pixel(snake[i].x, snake[i].y, 1);
    set_pixel(food.x, food.y, 1);
}

int point_equals(Point a, Point b) { 
    return a.x == b.x && a.y == b.y; 
}

void spawn_food(void) {
    for (;;) {
        Point p;
        p.x = rand() % COLS;
        p.y = rand() % ROWS;
        int coll = 0;
        for (int i = 0; i < snake_len; i++) {
            if (point_equals(snake[i], p)) { 
                coll = 1; 
                break; 
            }
        }
        if (!coll) { 
            food = p; 
            break; 
        }
    }
}

void move_snake(void) {
    Point head = snake[0];
    Point nh;
    nh.x = (head.x + dir_x + COLS) % COLS;
    nh.y = (head.y + dir_y + ROWS) % ROWS;

    for (int i = 0; i < snake_len; i++) {
        if (point_equals(snake[i], nh)) {
            init_game();
            return;
        }
    }

    for (int i = snake_len; i > 0; i--) snake[i] = snake[i - 1];
    snake[0] = nh;

    if (point_equals(nh, food)) {
        snake_len++;
        if (snake_len > MAX_SNAKE) snake_len = MAX_SNAKE;
        spawn_food();
    }
}

int read_axis_x(void) {
    ADC_SQR3 = 9;  
    ADC_CR2 |= (1 << 0);  
    while (!(ADC_SR & (1 << 1)));  
    uint32_t v = ADC_DR;
    ADC_CR2 &= ~(1 << 0);  
    if (v < 1400) return -1;
    if (v > 3000) return 1;
    return 0;
}

int read_axis_y(void) {
    ADC_SQR3 = 8;  
    ADC_CR2 |= (1 << 0);  
    while (!(ADC_SR & (1 << 1)));  
    uint32_t v = ADC_DR;
    ADC_CR2 &= ~(1 << 0);  
    if (v < 1400) return -1;
    if (v > 3000) return 1;
    return 0;
}

void read_joystick_and_update_direction(void) {
    int ax = read_axis_x();
    int ay = read_axis_y();
    if (ax == 1) { 
        if (!(dir_x == -1 && dir_y == 0)) { 
            dir_x = 1; 
            dir_y = 0; 
        } 
    } else if (ax == -1) { 
        if (!(dir_x == 1 && dir_y == 0)) { 
            dir_x = -1; 
            dir_y = 0; 
        } 
    } else if (ay == 1) { 
        if (!(dir_y == -1 && dir_x == 0)) { 
            dir_x = 0; 
            dir_y = 1; 
        } 
    } else if (ay == -1) { 
        if (!(dir_y == 1 && dir_x == 0)) { 
            dir_x = 0; 
            dir_y = -1; 
        } 
    }
}

int main(void) {
    SystemClock_Config();
    SysTick_Init();
    MX_GPIO_Init();
    MX_ADC1_Init();
    MX_TIM2_Init();

    srand(ms_now());
    init_game();

    while (1) {
        read_joystick_and_update_direction();
        if (ms_now() - last_move_tick >= MOVE_INTERVAL_MS) {
            move_snake();
            draw_snake_to_buf();
            last_move_tick = ms_now();
        }
        delay_ms(10);
    }
}


void SysTick_Handler(void) {
    systick_count++;
}


void TIM2_IRQHandler(void) {
    if (TIM2_SR & (1 << 0)) {  
        TIM2_SR &= ~(1 << 0);  
        scan_show_row(scan_row, framebuf[scan_row]);
        scan_row = (scan_row + 1) % ROWS;
    }
}

void SystemClock_Config(void) {
    
    RCC_CR |= (1 << 16);  
    while (!(RCC_CR & (1 << 17)));  

    
    FLASH_ACR |= 0x12;  

    
    RCC_CFGR &= ~(0xF << 18);
    RCC_CFGR |= (7 << 18);  
    RCC_CFGR |= (1 << 16);  

    RCC_CR |= (1 << 24);  
    while (!(RCC_CR & (1 << 25)));  

    RCC_CFGR &= ~(0x3 << 0);
    RCC_CFGR |= (0x2 << 0);  
    while (((RCC_CFGR >> 2) & 0x3) != 0x2);  
}

void MX_GPIO_Init(void) {
    
    RCC_APB2ENR |= (1 << 2) | (1 << 3);  

    
    for (int i = 0; i < ROWS; i++) {
        uint16_t pin = ROW_PINS[i];
        GPIO_TypeDef* port = ROW_PORTS[i];
        
        if (pin < GPIO_PIN_8) {
            port->CRL &= ~(0xF << (__builtin_ctz(pin) * 4));
            port->CRL |= (0x1 << (__builtin_ctz(pin) * 4));  
        } else {
            port->CRH &= ~(0xF << ((__builtin_ctz(pin) - 8) * 4));
            port->CRH |= (0x1 << ((__builtin_ctz(pin) - 8) * 4));  
        }
        GPIO_WritePin(port, pin, ROW_INACTIVE_LEVEL);
    }

    
    for (int i = 0; i < COLS; i++) {
        uint16_t pin = COL_PINS[i];
        GPIO_TypeDef* port = COL_PORTS[i];
        
        if (pin < GPIO_PIN_8) {
            port->CRL &= ~(0xF << (__builtin_ctz(pin) * 4));
            port->CRL |= (0x1 << (__builtin_ctz(pin) * 4));  
        } else {
            port->CRH &= ~(0xF << ((__builtin_ctz(pin) - 8) * 4));
            port->CRH |= (0x1 << ((__builtin_ctz(pin) - 8) * 4));  
        }
        GPIO_WritePin(port, pin, COL_INACTIVE_LEVEL);
    }

    
    GPIOA->CRL &= ~(0xF << (0 * 4));  
    GPIOA->CRL &= ~(0xF << (1 * 4));  
    GPIOB->CRL &= ~(0xF << (0 * 4));  
    GPIOB->CRL &= ~(0xF << (1 * 4));  
}

void MX_ADC1_Init(void) {
    RCC_APB2ENR |= (1 << 9);  

    ADC_CR2 = 0;
    ADC_CR1 = 0;
    ADC_CR2 |= (1 << 20);  
    ADC_CR2 |= (1 << 1);   
    ADC_CR2 |= (1 << 23);  
    
    
    ADC_SMPR2 |= (3 << 24);  
    ADC_SMPR2 |= (3 << 27);  
    
    ADC_CR2 |= (1 << 0);   
    delay_ms(1);           
}

void MX_TIM2_Init(void) {
    RCC_APB1ENR |= (1 << 0);  
    
    TIM2_PSC = 72 - 1;        
    TIM2_ARR = SCAN_INTERVAL_US - 1;  
    TIM2_DIER |= (1 << 0);    
    TIM2_CR1 |= (1 << 0);     
    
    
    NVIC_ISER0 |= (1 << 28);  
}