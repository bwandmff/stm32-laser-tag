/**
 * @mfile main.c
 * @brief V-Pro Vest STM32F103 Main Entry
 * @version 1.0
 */

#include "main.h"
#include "protocol.h"
#include "wifi.h"
#include "ir_receiver.h"
#include "led_strip.h"
#include "vibration.h"
#include "mpu6050.h"
#include "battery.h"

// ============================================================================
// Global Variables
// ============================================================================

GameState_t g_game_state = STATE_IDLE;
PlayerInfo_t g_player = {
    .team_id = 0,
    .player_id = 0,
    .hp = 100,
    .lives = 3
};

DeviceInfo_t g_device = {
    .device_id = 0x56455331,  // "VES1"
    .firmware_ver = 0x0100
};

// Hit zones
typedef enum {
    ZONE_HEAD_FRONT = 0,
    ZONE_CHEST_FRONT,
    ZONE_BACK,
    ZONE_HEAD_BACK
} HitZone_t;

// ============================================================================
// System Initialization
// ============================================================================

static void System_Init(void) {
    // Debug UART
    Debug_USART_Init();
    printf("\r\n=== V-Pro Vest v1.0 ===\r\n");
    
    // Initialize peripherals
    LED_Init();
    Battery_Init();
    
    // IR Receivers
    IR_Receiver_Init();
    
    // Feedback
    LED_Strip_Init();
    Vibration_Init();
    
    // Sensors
    MPU6050_Init();
    
    // Communication
    WiFi_Init();
    
    // Startup animation
    LED_Strip_SetColor(COLOR_WHITE);
    Delay_MS(500);
    LED_Strip_Clear();
    
    printf("System initialized\r\n");
}

static void Game_Init(void) {
    g_game_state = STATE_CONNECTING;
    
    // Connect to WiFi
    WiFi_Connect(WIFI_SSID, WIFI_PASS);
    
    // Wait for connection
    uint32_t timeout = 10000;
    while (!WiFi_IsConnected() && timeout > 0) {
        Delay_MS(100);
        timeout -= 100;
    }
    
    if (WiFi_IsConnected()) {
        printf("WiFi connected\r\n");
        
        // Register with server
        Protocol_SendRegister(&g_device, &g_player);
        
        g_game_state = STATE_WAITING;
    } else {
        printf("WiFi connection failed\r\n");
        g_game_state = STATE_IDLE;
    }
}

// ============================================================================
// Main Loop
// ============================================================================

int main(void) {
    // System init
    System_Init();
    
    // Game init
    Game_Init();
    
    printf("Entering main loop\r\n");
    
    // Main loop
    while (1) {
        // Handle WiFi messages
        WiFi_Process();
        
        // Process IR receiver hits
        IR_Receiver_Process();
        
        // Update LED strip
        LED_Strip_Update();
        
        // Handle commands
        Protocol_Process();
        
        // Watchdog feed
        IWDG_Feed();
        
        Delay_MS(10);
    }
}

// ============================================================================
// Interrupt Handlers
// ============================================================================

void EXTI0_IRQHandler(void) {
    if (EXTI_GetITStatus(EXTI_Line0) != RESET) {
        EXTI_ClearITPendingBit(EXTI_Line0);
        
        // IR Sensor 1 hit (head front)
        IR_Receiver_HandleHit(ZONE_HEAD_FRONT);
    }
}

void EXTI1_IRQHandler(void) {
    if (EXTI_GetITStatus(EXTI_Line1) != RESET) {
        EXTI_ClearITPendingBit(EXTI_Line1);
        IR_Receiver_HandleHit(ZONE_CHEST_FRONT);
    }
}

void EXTI2_IRQHandler(void) {
    if (EXTI_GetITStatus(EXTI_Line2) != RESET) {
        EXTI_ClearITPendingBit(EXTI_Line2);
        IR_Receiver_HandleHit(ZONE_BACK);
    }
}

void EXTI3_IRQHandler(void) {
    if (EXTI_GetITStatus(EXTI_Line3) != RESET) {
        EXTI_ClearITPendingBit(EXTI_Line3);
        IR_Receiver_HandleHit(ZONE_HEAD_BACK);
    }
}

void USART1_IRQHandler(void) {
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET) {
        uint8_t data = USART_ReceiveData(USART1);
        WiFi_RxHandler(data);
    }
}

// ============================================================================
// Callbacks
// ============================================================================

void On_HitDetected(uint8_t zone, uint32_t ir_data) {
    if (g_game_state != STATE_PLAYING) return;
    
    // Decode IR packet
    uint8_t shooter_id = (ir_data >> 8) & 0xFF;
    uint8_t shooter_team = (ir_data >> 24) & 0x03;
    uint8_t damage = (ir_data >> 16) & 0x0F;
    
    // Ignore friendly fire
    if (shooter_team == g_player.team_id) return;
    
    // Calculate actual damage based on zone
    uint8_t actual_damage = damage;
    if (zone == ZONE_HEAD_FRONT || zone == ZONE_HEAD_BACK) {
        actual_damage *= 2;  // Headshot!
    }
    
    // Apply damage
    if (actual_damage >= g_player.hp) {
        g_player.hp = 0;
        g_player.lives--;
    } else {
        g_player.hp -= actual_damage;
    }
    
    // Feedback
    LED_Strip_PlayHitEffect();
    Vibration_Vibrate(actual_damage * 20);
    
    // Send hit report to server
    Protocol_SendHit(g_player.player_id, shooter_id, zone, actual_damage,
                    g_player.hp, g_player.lives);
    
    printf("Hit! Zone=%d, Shooter=%d, Damage=%d, HP=%d, Lives=%d\r\n",
           zone, shooter_id, actual_damage, g_player.hp, g_player.lives);
}

void On_GameStart(GameStartData_t *data) {
    g_game_state = STATE_PLAYING;
    g_player.team_id = data->team_id;
    g_player.player_id = data->player_id;
    g_player.hp = data->init_hp;
    g_player.lives = data->init_lives;
    
    // Set team color
    if (data->team_id == TEAM_RED) {
        LED_Strip_SetColor(COLOR_RED);
    } else {
        LED_Strip_SetColor(COLOR_BLUE);
    }
    
    Vibration_Vibrate(500);
    
    printf("Game started! Team=%d, Player=%d\r\n", data->team_id, data->player_id);
}

void On_GameEnd(GameEndData_t *data) {
    g_game_state = STATE_GAMEOVER;
    
    // Victory/defeat animation
    if (data->winner == g_player.team_id) {
        LED_Strip_SetColor(COLOR_GREEN);
        Vibration_Vibrate(1000);
    } else {
        LED_Strip_SetColor(COLOR_RED);
    }
    
    printf("Game over! Winner=Team%d\r\n", data->winner);
}

void On_HPUpdate(HPUpdateData_t *data) {
    g_player.hp = data->hp;
    g_player.lives = data->lives;
    
    // Update LED based on HP
    if (data->hp > 60) {
        // Healthy - team color
        if (g_player.team_id == TEAM_RED) {
            LED_Strip_SetColor(COLOR_RED);
        } else {
            LED_Strip_SetColor(COLOR_BLUE);
        }
    } else if (data->hp > 30) {
        // Warning - yellow
        LED_Strip_SetColor(COLOR_YELLOW);
    } else {
        // Critical - orange
        LED_Strip_SetColor(COLOR_ORANGE);
    }
    
    if (data->lives == 0 || data->hp == 0) {
        LED_Strip_Clear();
    }
}
