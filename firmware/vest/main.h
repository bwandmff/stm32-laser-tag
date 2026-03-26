/**
 * @file main.h
 * @brief V-Pro Vest Main Header
 */

#ifndef __MAIN_H
#define __MAIN_H

#include <stdint.h>
#include <stdio.h>
#include "stm32f10x.h"

// ============================================================================
// Configuration
// ============================================================================

#define WIFI_SSID     "TacticalArena"
#define WIFI_PASS     "arena2026"
#define SERVER_IP     "192.168.1.100"
#define SERVER_PORT   9001

// ============================================================================
// Game States
// ============================================================================

typedef enum {
    STATE_IDLE = 0,
    STATE_CONNECTING,
    STATE_WAITING,
    STATE_PLAYING,
    STATE_GAMEOVER
} GameState_t;

// ============================================================================
// Teams
// ============================================================================

#define TEAM_RED   1
#define TEAM_BLUE  2

// ============================================================================
// Structures
// ============================================================================

typedef struct {
    uint8_t team_id;
    uint8_t player_id;
    uint8_t hp;
    uint8_t lives;
} PlayerInfo_t;

typedef struct {
    uint32_t device_id;
    uint16_t firmware_ver;
} DeviceInfo_t;

typedef struct {
    uint8_t team_id;
    uint8_t player_id;
    uint8_t init_hp;
    uint8_t init_lives;
} GameStartData_t;

typedef struct {
    uint8_t winner;
} GameEndData_t;

typedef struct {
    uint8_t hp;
    uint8_t lives;
} HPUpdateData_t;

// ============================================================================
// Function Declarations
// ============================================================================

// System
void System_Init(void);
void Delay_MS(uint32_t ms);

// Callbacks
void On_HitDetected(uint8_t zone, uint32_t ir_data);
void On_GameStart(GameStartData_t *data);
void On_GameEnd(GameEndData_t *data);
void On_HPUpdate(HPUpdateData_t *data);

// ============================================================================
// LED Colors
// ============================================================================

typedef enum {
    COLOR_NONE = 0,
    COLOR_RED,
    COLOR_BLUE,
    COLOR_GREEN,
    COLOR_YELLOW,
    COLOR_ORANGE,
    COLOR_WHITE
} LEDColor_t;

// ============================================================================
// Hardware Macros
// ============================================================================

// LED Status (PC13)
#define LED_INIT()     do { RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE); \
                             GPIO_InitTypeDef GPIO_InitStructure; \
                             GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13; \
                             GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; \
                             GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz; \
                             GPIO_Init(GPIOC, &GPIO_InitStructure); } while(0)
#define LED_ON()       GPIO_SetBits(GPIOC, GPIO_Pin_13)
#define LED_OFF()      GPIO_ResetBits(GPIOC, GPIO_Pin_13)
#define LED_TOGGLE()   GPIO_ToggleBits(GPIOC, GPIO_Pin_13)

// Vibration Motors (PC0-PC3)
#define VIB1_INIT()    do { RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE); \
                             GPIO_InitTypeDef GPIO_InitStructure; \
                             GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0; \
                             GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; \
                             GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz; \
                             GPIO_Init(GPIOC, &GPIO_InitStructure); } while(0)
#define VIB1_ON()      GPIO_SetBits(GPIOC, GPIO_Pin_0)
#define VIB1_OFF()     GPIO_ResetBits(GPIOC, GPIO_Pin_0)

// Debug UART (PA9/PA10)
#define Debug_USART_Init() do { \
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 | RCC_APB2Periph_GPIOA, ENABLE); \
    GPIO_InitTypeDef GPIO_InitStructure; \
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9; \
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; \
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; \
    GPIO_Init(GPIOA, &GPIO_InitStructure); \
    USART_InitTypeDef USART_InitStructure; \
    USART_InitStructure.USART_BaudRate = 115200; \
    USART_InitStructure.USART_WordLength = USART_WordLength_8b; \
    USART_InitStructure.USART_StopBits = USART_StopBits_1; \
    USART_InitStructure.USART_Parity = USART_Parity_No; \
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None; \
    USART_InitStructure.USART_Mode = USART_Mode_Tx; \
    USART_Init(USART1, &USART_InitStructure); \
    USART_Cmd(USART1, ENABLE); \
} while(0)

#define Debug_USART_SendByte(c) do { USART_SendData(USART1, c); \
                                     while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET); } while(0)

// Retarget printf
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)

#endif /* __MAIN_H */
