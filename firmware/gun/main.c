/**
 * @file main.c
 * @brief T-Pro Gun STM32F407 Main Entry
 * @version 1.0
 */

#include "main.h"
#include "protocol.h"
#include "wifi.h"
#include "ir_emitter.h"
#include "trigger.h"
#include "display.h"
#include "sound.h"
#include "vibration.h"
#include "battery.h"

// ============================================================================
// Global Variables
// ============================================================================

GameState_t g_game_state = STATE_IDLE;
PlayerInfo_t g_player = {
    .team_id = 0,
    .player_id = 0,
    .hp = 100,
    .lives = 3,
    .ammo = 30,
    .max_ammo = 30
};

DeviceInfo_t g_device = {
    .device_id = 0x47454E31,  // "GEN1"
    .firmware_ver = 0x0100,
    .battery_level = 100
};

// ============================================================================
// System Initialization
// ============================================================================

static void System_Init(void) {
    // Debug UART
    Debug_USART_Init();
    printf("\r\n=== T-Pro Gun v1.0 ===\r\n");
    
    // Initialize peripherals
    LED_Init();
    Key_Init();
    Battery_Init();
    
    // Game subsystems
    Trigger_Init();
    IR_Emitter_Init();
    Display_Init();
    Sound_Init();
    Vibration_Init();
    
    // Communication
    WiFi_Init();
    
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
        
        // Handle trigger input
        Trigger_Process();
        
        // Update display
        Display_Update();
        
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

void USART1_IRQHandler(void) {
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET) {
        uint8_t data = USART_ReceiveData(USART1);
        WiFi_RxHandler(data);
    }
}

void TIM2_IRQHandler(void) {
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET) {
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
        
        // PWM for IR modulation
        static uint8_t pwm_count = 0;
        pwm_count++;
        
        // 38kHz modulation (toggle every ~13µs)
        if (pwm_count < 50) {
            IR_EMIT_ON();
        } else {
            IR_EMIT_OFF();
        }
        if (pwm_count >= 100) pwm_count = 0;
    }
}

// ============================================================================
// Callbacks
// ============================================================================

void On_Trigger_Press(void) {
    if (g_game_state == STATE_PLAYING) {
        if (g_player.ammo > 0 && Game_CanShoot()) {
            // Fire!
            IR_Emitter_SendShot(g_player.player_id, g_player.team_id, 
                              g_device.weapon_type, g_device.damage);
            
            g_player.ammo--;
            Sound_Play(SOUND_SHOOT);
            Vibration_Vibrate(50);
            
            Display_UpdateAmmo(g_player.ammo);
            
            printf("Shot fired! Ammo: %d\r\n", g_player.ammo);
        } else {
            // Empty click
            Sound_Play(SOUND_EMPTY);
        }
    }
}

void On_Trigger_LongPress(void) {
    if (g_game_state == STATE_PLAYING && g_player.ammo < g_player.max_ammo) {
        // Reload
        Game_StartReload();
        Sound_Play(SOUND_RELOAD);
        
        printf("Reloading...\r\n");
    }
}

void On_GameStart(GameStartData_t *data) {
    g_game_state = STATE_PLAYING;
    g_player.team_id = data->team_id;
    g_player.player_id = data->player_id;
    g_player.hp = data->init_hp;
    g_player.lives = data->init_lives;
    g_player.ammo = g_player.max_ammo;
    
    Display_ShowGame();
    Sound_Play(SOUND_START);
    
    printf("Game started! Team=%d, Player=%d\r\n", data->team_id, data->player_id);
}

void On_GameEnd(GameEndData_t *data) {
    g_game_state = STATE_GAMEOVER;
    
    if (data->winner == g_player.team_id) {
        Sound_Play(SOUND_VICTORY);
    } else {
        Sound_Play(SOUND_DEFEAT);
    }
    
    Display_ShowGameOver(data->winner, data->player_rank);
    
    printf("Game over! Winner=Team%d, Rank=%d\r\n", data->winner, data->player_rank);
}

void On_HitReceive(HitData_t *data) {
    if (data->hp_remain < g_player.hp) {
        g_player.hp = data->hp_remain;
        g_player.lives = data->lives_left;
        
        Sound_Play(SOUND_HIT);
        Vibration_Vibrate(data->damage * 20);
        Display_FlashHit();
        
        printf("Hit! HP=%d, Lives=%d\r\n", g_player.hp, g_player.lives);
    }
}

void On_HPUpdate(HPUpdateData_t *data) {
    g_player.hp = data->hp;
    g_player.lives = data->lives;
    
    Display_UpdateHP(g_player.hp, g_player.lives);
}

void On_ReloadComplete(void) {
    g_player.ammo = g_player.max_ammo;
    Display_UpdateAmmo(g_player.ammo);
    Sound_Play(SOUND_RELOAD_DONE);
    
    printf("Reload complete\r\n");
}
