/**
 * @file main.h
 * @brief T-Pro Gun Main Header
 */

#ifndef __MAIN_H
#define __MAIN_H

#include <stdint.h>
#include <stdio.h>
#include "stm32f4xx.h"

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
    STATE_RELOADING,
    STATE_GAMEOVER
} GameState_t;

// ============================================================================
// Structures
// ============================================================================

typedef struct {
    uint8_t team_id;
    uint8_t player_id;
    uint8_t hp;
    uint8_t lives;
    uint8_t ammo;
    uint8_t max_ammo;
    uint16_t score;
    uint16_t kills;
} PlayerInfo_t;

typedef struct {
    uint32_t device_id;
    uint16_t firmware_ver;
    uint8_t battery_level;
    uint8_t weapon_type;
    uint8_t damage;
    uint8_t rssi;
} DeviceInfo_t;

typedef struct {
    uint8_t team_id;
    uint8_t player_id;
    uint8_t init_hp;
    uint8_t init_lives;
    uint16_t duration;
} GameStartData_t;

typedef struct {
    uint8_t winner;
    uint8_t player_rank;
    uint16_t score;
} GameEndData_t;

typedef struct {
    uint8_t target_id;
    uint8_t shooter_id;
    uint8_t hit_zone;
    uint8_t damage;
    uint8_t hp_remain;
    uint8_t lives_left;
} HitData_t;

typedef struct {
    uint8_t hp;
    uint8_t lives;
} HPUpdateData_t;

// ============================================================================
// Function Declarations
// ============================================================================

// System
void System_Init(void);
void Game_Init(void);
void Delay_MS(uint32_t ms);
void IWDG_Feed(void);

// Callbacks
void On_Trigger_Press(void);
void On_Trigger_LongPress(void);
void On_GameStart(GameStartData_t *data);
void On_GameEnd(GameEndData_t *data);
void On_HitReceive(HitData_t *data);
void On_HPUpdate(HPUpdateData_t *data);
void On_ReloadComplete(void);

// ============================================================================
// Hardware Abstraction
// ============================================================================

// LED
#define LED_INIT()     do { RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE); \
                             GPIO_InitTypeDef GPIO_InitStructure; \
                             GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13; \
                             GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT; \
                             GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz; \
                             GPIO_Init(GPIOC, &GPIO_InitStructure); } while(0)
#define LED_ON()       GPIO_SetBits(GPIOC, GPIO_Pin_13)
#define LED_OFF()      GPIO_ResetBits(GPIOC, GPIO_Pin_13)
#define LED_TOGGLE()   GPIO_ToggleBits(GPIOC, GPIO_Pin_13)

// IR Emitter
#define IR_EMIT_INIT() do { RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE); \
                             GPIO_InitTypeDef GPIO_InitStructure; \
                             GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0; \
                             GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT; \
                             GPIO_InitStructure.GPIO_OType = GPIO_OType_PP; \
                             GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; \
                             GPIO_Init(GPIOA, &GPIO_InitStructure); } while(0)
#define IR_EMIT_ON()   GPIO_SetBits(GPIOA, GPIO_Pin_0)
#define IR_EMIT_OFF()  GPIO_ResetBits(GPIOA, GPIO_Pin_0)

// Vibration
#define VIB_INIT()     do { RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE); \
                             GPIO_InitTypeDef GPIO_InitStructure; \
                             GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14; \
                             GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT; \
                             GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz; \
                             GPIO_Init(GPIOC, &GPIO_InitStructure); } while(0)
#define VIB_ON()       GPIO_SetBits(GPIOC, GPIO_Pin_14)
#define VIB_OFF()      GPIO_ResetBits(GPIOC, GPIO_Pin_14)

// Debug UART (PA9/PA10)
#define Debug_USART_Init() do { \
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE); \
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE); \
    GPIO_InitTypeDef GPIO_InitStructure; \
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9 | GPIO_Pin_10; \
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF; \
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; \
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP; \
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP; \
    GPIO_Init(GPIOA, &GPIO_InitStructure); \
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource9, GPIO_AF_USART1); \
    USART_InitTypeDef USART_InitStructure; \
    USART_InitStructure.USART_BaudRate = 115200; \
    USART_InitStructure.USART_WordLength = USART_WordLength_8b; \
    USART_InitStructure.USART_StopBits = USART_StopBits_1; \
    USART_InitStructure.USART_Parity = USART_Parity_No; \
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None; \
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx; \
    USART_Init(USART1, &USART_InitStructure); \
    USART_Cmd(USART1, ENABLE); \
} while(0)

#define Debug_USART_SendByte(c) do { USART_SendData(USART1, c); \
                                     while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET); } while(0)

// Retarget printf
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)

#endif /* __MAIN_H */
