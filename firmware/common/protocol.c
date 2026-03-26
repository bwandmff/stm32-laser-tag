/**
 * @file protocol.c
 * @brief STM32 Laser Tag Protocol Implementation
 */

#include "protocol.h"
#include <string.h>

// ============================================================================
// CRC8 Table (CRC-8/SMBUS)
// ============================================================================

static const uint8_t crc8_table[256] = {
    0x00, 0x07, 0x0E, 0x09, 0x1C, 0x1B, 0x12, 0x15,
    0x38, 0x3F, 0x36, 0x31, 0x24, 0x23, 0x2A, 0x2D,
    0x70, 0x77, 0x7E, 0x79, 0x6C, 0x6B, 0x62, 0x65,
    0x48, 0x4F, 0x46, 0x41, 0x54, 0x53, 0x5A, 0x5D,
    0xE0, 0xE7, 0xEE, 0xE9, 0xFC, 0xFB, 0xF2, 0xF5,
    0xD8, 0xDF, 0xD6, 0xD1, 0xC4, 0xC3, 0xCA, 0xCD,
    0x90, 0x97, 0x9E, 0x99, 0x8C, 0x8B, 0x82, 0x85,
    0xA8, 0xAF, 0xA6, 0xA1, 0xB4, 0xB3, 0xBA, 0xBD,
    0xC7, 0xC0, 0xC9, 0xCE, 0xDB, 0xDC, 0xD5, 0xD2,
    0xFF, 0xF8, 0xF1, 0xF6, 0xE1, 0xE6, 0xEF, 0xE8,
    0xBD, 0xBA, 0xB3, 0xB4, 0xA1, 0xA6, 0xAF, 0xA8,
    0x8D, 0x8A, 0x83, 0x84, 0x91, 0x96, 0x9F, 0x98,
    0x23, 0x24, 0x2D, 0x2A, 0x3F, 0x38, 0x31, 0x36,
    0x1B, 0x1C, 0x15, 0x12, 0x07, 0x00, 0x09, 0x0E,
    0x53, 0x54, 0x5D, 0x5A, 0x4F, 0x48, 0x41, 0x46,
    0x6B, 0x6C, 0x65, 0x62, 0x77, 0x70, 0x79, 0x7E,
    0x89, 0x8E, 0x87, 0x80, 0x95, 0x92, 0x9B, 0x9C,
    0xB1, 0xB6, 0xBF, 0xB8, 0xAD, 0xAA, 0xA3, 0xA4,
    0xF9, 0xFE, 0xF7, 0xF0, 0xE5, 0xE2, 0xEB, 0xEC,
    0xC1, 0xC6, 0xCF, 0xC8, 0xDD, 0xDA, 0xD3, 0xD4,
    0x69, 0x6E, 0x67, 0x60, 0x75, 0x72, 0x7B, 0x7C,
    0x51, 0x56, 0x5F, 0x58, 0x4D, 0x4A, 0x43, 0x44,
    0x19, 0x1E, 0x17, 0x10, 0x05, 0x02, 0x0B, 0x0C,
    0x21, 0x26, 0x2F, 0x28, 0x3D, 0x3A, 0x33, 0x34,
    0x4E, 0x49, 0x40, 0x47, 0x52, 0x55, 0x5C, 0x5B,
    0x76, 0x71, 0x78, 0x7F, 0x6A, 0x6D, 0x64, 0x63,
    0x3E, 0x39, 0x30, 0x37, 0x22, 0x25, 0x2C, 0x2B,
    0x06, 0x01, 0x08, 0x0F, 0x1A, 0x1D, 0x14, 0x13,
    0xAE, 0xA9, 0xA0, 0xA7, 0xB2, 0xB5, 0xBC, 0xBB,
    0x96, 0x91, 0x98, 0x9F, 0x8A, 0x8D, 0x84, 0x83,
    0xDE, 0xD9, 0xD0, 0xD7, 0xC2, 0xC5, 0xCC, 0xCB,
    0xE6, 0xE1, 0xE8, 0xEF, 0xFA, 0xFD, 0xF4, 0xF3,
    0x01
};

// ============================================================================
// Static Variables
// ============================================================================

static uint32_t s_device_id = 0;
static uint8_t s_tx_seq = 0;
static uint8_t s_rx_seq = 0;

// ============================================================================
// CRC Functions
// ============================================================================

uint8_t Protocol_CalcCRC8(const uint8_t *data, uint16_t len) {
    uint8_t crc = 0;
    
    while (len--) {
        crc = crc8_table[crc ^ *data++];
    }
    
    return crc;
}

bool Protocol_IsValidFrame(const protocol_frame_t *frame) {
    if (!frame) return false;
    if (frame->head != FRAME_HEAD) return false;
    if (frame->tail != FRAME_TAIL) return false;
    if (frame->len > FRAME_MAX_DATA_LEN) return false;
    
    // Verify CRC
    uint8_t crc = Protocol_CalcCRC8((const uint8_t*)frame + 1, 
                                   3 + frame->len + 4); // TYPE + LEN + DATA + DEVICE_ID
    return (crc == frame->crc);
}

// ============================================================================
// Frame Pack/Unpack
// ============================================================================

int Protocol_PackFrame(uint8_t type, uint32_t device_id,
                     const uint8_t *data, uint8_t len,
                     uint8_t *output, uint16_t output_len) {
    if (!output || output_len < FRAME_MIN_LEN + len) {
        return -1;
    }
    
    // Build frame
    output[0] = FRAME_HEAD;
    output[1] = type;
    output[2] = len;
    
    // Device ID (big endian)
    output[3] = (device_id >> 24) & 0xFF;
    output[4] = (device_id >> 16) & 0xFF;
    output[5] = (device_id >> 8) & 0xFF;
    output[6] = device_id & 0xFF;
    
    // Data
    if (data && len > 0) {
        memcpy(&output[7], data, len);
    }
    
    // Calculate CRC over header + device_id + data
    uint8_t crc = Protocol_CalcCRC8(&output[1], 3 + 4 + len);
    output[7 + len] = crc;
    
    // Tail
    output[7 + len + 1] = FRAME_TAIL;
    
    return FRAME_MIN_LEN + len;
}

int Protocol_UnpackFrame(const uint8_t *data, uint16_t len, protocol_frame_t *frame) {
    if (!data || !frame || len < FRAME_MIN_LEN) {
        return -1;
    }
    
    // Check head
    if (data[0] != FRAME_HEAD) {
        return -2;  // Invalid head
    }
    
    uint8_t frame_len = data[2] + FRAME_MIN_LEN;
    if (len < frame_len) {
        return -3;  // Incomplete frame
    }
    
    // Copy frame
    memcpy(frame, data, frame_len);
    
    // Validate
    if (frame->tail != FRAME_TAIL) {
        return -4;  // Invalid tail
    }
    
    // Verify CRC
    uint8_t crc = Protocol_CalcCRC8(&data[1], 3 + 4 + frame->len);
    if (crc != frame->crc) {
        return -5;  // CRC error
    }
    
    return 0;
}

// ============================================================================
// Send Functions
// ============================================================================

int Protocol_SendHeartbeat(uint32_t device_id, uint8_t battery, int8_t rssi, uint8_t temp) {
    payload_heartbeat_t payload = {
        .battery = battery,
        .rssi = rssi,
        .temp = temp,
        .status = 0
    };
    
    uint8_t buf[FRAME_MAX_LEN];
    int len = Protocol_PackFrame(MSG_HEARTBEAT, device_id,
                                (uint8_t*)&payload, sizeof(payload),
                                buf, sizeof(buf));
    
    if (len > 0) {
        // TODO: Send via WiFi/UART
        // WiFi_Send(buf, len);
    }
    
    return len;
}

int Protocol_SendRegister(uint32_t device_id, uint8_t device_type,
                        uint8_t team_id, uint8_t player_id) {
    payload_register_t payload = {
        .device_type = device_type,
        .hw_ver = 0x01,
        .fw_ver = 0x0100,
        .team_id = team_id,
        .player_id = player_id,
        .reserved = {0}
    };
    
    uint8_t buf[FRAME_MAX_LEN];
    int len = Protocol_PackFrame(MSG_REGISTER, device_id,
                                (uint8_t*)&payload, sizeof(payload),
                                buf, sizeof(buf));
    
    if (len > 0) {
        // TODO: Send via WiFi/UART
    }
    
    return len;
}

int Protocol_SendShot(uint32_t device_id, uint8_t shooter_id, uint8_t team_id,
                    uint8_t weapon_id, uint8_t damage, uint8_t ammo_left) {
    payload_shot_t payload = {
        .shooter_id = shooter_id,
        .team_id = team_id,
        .weapon_id = weapon_id,
        .damage = damage,
        .ammo_left = ammo_left,
        .reserved = 0
    };
    
    uint8_t buf[FRAME_MAX_LEN];
    int len = Protocol_PackFrame(MSG_SHOT, device_id,
                                (uint8_t*)&payload, sizeof(payload),
                                buf, sizeof(buf));
    
    if (len > 0) {
        // TODO: Send via WiFi/UART
    }
    
    return len;
}

int Protocol_SendHit(uint32_t device_id, uint8_t target_id, uint8_t shooter_id,
                   uint8_t hit_zone, uint8_t damage, uint8_t hp_remain, uint8_t lives_left) {
    payload_hit_t payload = {
        .target_id = target_id,
        .shooter_id = shooter_id,
        .hit_zone = hit_zone,
        .damage = damage,
        .hp_remain = hp_remain,
        .lives_left = lives_left
    };
    
    uint8_t buf[FRAME_MAX_LEN];
    int len = Protocol_PackFrame(MSG_HIT, device_id,
                                (uint8_t*)&payload, sizeof(payload),
                                buf, sizeof(buf));
    
    if (len > 0) {
        // TODO: Send via WiFi/UART
    }
    
    return len;
}

int Protocol_SendReload(uint32_t device_id, uint8_t player_id, uint8_t ammo_before) {
    payload_reload_t payload = {
        .player_id = player_id,
        .ammo_before = ammo_before
    };
    
    uint8_t buf[FRAME_MAX_LEN];
    int len = Protocol_PackFrame(MSG_RELOAD, device_id,
                                (uint8_t*)&payload, sizeof(payload),
                                buf, sizeof(buf));
    
    if (len > 0) {
        // TODO: Send via WiFi/UART
    }
    
    return len;
}

// ============================================================================
// Parse Functions
// ============================================================================

void Protocol_ParseGameStart(const payload_game_start_t *payload) {
    if (!payload) return;
    
    // TODO: Call game state update
    // Game_SetState(STATE_PLAYING);
    // Game_SetTeam(payload->team_id);
    // Game_SetHP(payload->init_hp, payload->init_lives);
    
    (void)payload;
}

void Protocol_ParseGameEnd(const payload_game_end_t *payload) {
    if (!payload) return;
    
    // TODO: Call game state update
    // Game_SetState(STATE_GAMEOVER);
    
    (void)payload;
}

void Protocol_ParseHPUpdate(const payload_hp_update_t *payload) {
    if (!payload) return;
    
    // TODO: Update display and feedback
    // Display_UpdateHP(payload->hp, payload->lives);
    // if (payload->status == STATUS_DEAD) Vibration_Vibrate(500);
    
    (void)payload;
}

void Protocol_ParseKillFeedback(const payload_kill_feedback_t *payload) {
    if (!payload) return;
    
    // TODO: Show kill feed
    // UI_ShowKill(payload->killer_id, payload->victim_id);
    
    (void)payload;
}
