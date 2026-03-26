/**
 * @file protocol.h
 * @brief STM32 Laser Tag Communication Protocol
 * @version 1.0
 */

#ifndef __PROTOCOL_H
#define __PROTOCOL_H

#include <stdint.h>
#include <stdbool.h>

// ============================================================================
// Frame Structure
// ============================================================================

#define FRAME_HEAD          0x55
#define FRAME_TAIL          0xAA
#define FRAME_MIN_LEN       7
#define FRAME_MAX_DATA_LEN  64
#define FRAME_MAX_LEN       (FRAME_MIN_LEN + FRAME_MAX_DATA_LEN)

#pragma pack(push, 1)
typedef struct {
    uint8_t head;           // 0x55
    uint8_t type;            // Message type
    uint8_t len;            // Data length (0-64)
    uint32_t device_id;      // Device ID
    uint8_t data[FRAME_MAX_DATA_LEN];  // Payload
    uint8_t crc;             // CRC8
    uint8_t tail;            // 0xAA
} protocol_frame_t;
#pragma pack(pop)

// ============================================================================
// Message Types - Device to Server
// ============================================================================

#define MSG_HEARTBEAT       0x01
#define MSG_REGISTER        0x02
#define MSG_SHOT           0x10
#define MSG_HIT            0x11
#define MSG_RELOAD         0x12
#define MSG_DEATH          0x13
#define MSG_RESPAWN        0x14
#define MSG_GAME_OVER      0x15
#define MSG_STATUS_QUERY    0x20

// ============================================================================
// Message Types - Server to Device
// ============================================================================

#define MSG_HEARTBEAT_ACK   0x81
#define MSG_REGISTER_ACK    0x82
#define MSG_GAME_START      0x90
#define MSG_GAME_END        0x91
#define MSG_HP_UPDATE       0x92
#define MSG_KILL_FEEDBACK   0x93
#define MSG_DEVICE_CTRL     0xA0
#define MSG_CONFIG_UPDATE   0xA1
#define MSG_SYNC_TIME       0xB0
#define MSG_BROADCAST       0xB1

// ============================================================================
// Device Types
// ============================================================================

#define DEVICE_TYPE_GUN     0x01
#define DEVICE_TYPE_VEST    0x02
#define DEVICE_TYPE_HUB     0x03

// ============================================================================
// Team IDs
// ============================================================================

#define TEAM_NONE           0x00
#define TEAM_RED            0x01
#define TEAM_BLUE           0x02

// ============================================================================
// Weapon Types
// ============================================================================

#define WEAPON_RIFLE        0x01
#define WEAPON_SMG          0x02
#define WEAPON_SNIPER       0x03
#define WEAPON_SHOTGUN      0x04

// ============================================================================
// Hit Zones
// ============================================================================

#define ZONE_HEAD           0x01
#define ZONE_CHEST          0x02
#define ZONE_BACK           0x03
#define ZONE_SHOULDER       0x04

// ============================================================================
// Player Status
// ============================================================================

#define STATUS_ALIVE        0x01
#define STATUS_DEAD         0x02
#define STATUS_VICTORY       0x03

// ============================================================================
// Game Modes
// ============================================================================

#define GAME_MODE_TDM       0x01  // Team Deathmatch
#define GAME_MODE_TERRITORY  0x02  // Territory
#define GAME_MODE_BREAKOUT   0x03  // Breakout
#define GAME_MODE_SNIPER    0x04  // Sniper
#define GAME_MODE_CTF        0x05  // Capture The Flag

// ============================================================================
// Error Codes
// ============================================================================

#define ERR_OK              0x00
#define ERR_CRC             0x01
#define ERR_FRAME           0x02
#define ERR_TIMEOUT         0x03
#define ERR_BUSY            0x04
#define ERR_INVALID         0x05
#define ERR_NOT_REG         0x10
#define ERR_NO_GAME         0x11
#define ERR_ALREADY_REG     0x12

// ============================================================================
// Payload Structures
// ============================================================================

// Heartbeat Payload (4 bytes)
typedef struct {
    uint8_t battery;      // 0-100%
    int8_t rssi;          // -100~0 dBm
    uint8_t temp;         // Temperature
    uint8_t status;       // Device status flags
} payload_heartbeat_t;

// Register Payload (8 bytes)
typedef struct {
    uint8_t device_type;  // DEVICE_TYPE_*
    uint8_t hw_ver;       // Hardware version
    uint16_t fw_ver;      // Firmware version (BCD)
    uint8_t team_id;       // TEAM_*
    uint8_t player_id;     // Player ID 1-255
    uint8_t reserved[2];  // Padding
} payload_register_t;

// Register ACK Payload (2 bytes)
typedef struct {
    uint8_t result;       // ERR_*
    uint8_t assigned_id;   // Server-assigned ID
} payload_register_ack_t;

// Shot Payload (6 bytes)
typedef struct {
    uint8_t shooter_id;   // Shooter player ID
    uint8_t team_id;      // Shooter team
    uint8_t weapon_id;    // WEAPON_*
    uint8_t damage;       // Damage value
    uint8_t ammo_left;    // Remaining ammo
    uint8_t reserved;     // Padding
} payload_shot_t;

// Hit Payload (6 bytes)
typedef struct {
    uint8_t target_id;    // Target player ID
    uint8_t shooter_id;    // Shooter player ID
    uint8_t hit_zone;      // ZONE_*
    uint8_t damage;        // Damage received
    uint8_t hp_remain;     // Remaining HP
    uint8_t lives_left;    // Remaining lives
} payload_hit_t;

// Reload Payload (2 bytes)
typedef struct {
    uint8_t player_id;    // Player requesting reload
    uint8_t ammo_before;    // Ammo before reload
} payload_reload_t;

// Game Start Payload (8 bytes)
typedef struct {
    uint16_t game_id;      // Game ID
    uint8_t game_mode;     // GAME_MODE_*
    uint8_t team_id;       // Assigned team
    uint8_t player_id;     // Player ID
    uint8_t init_hp;       // Initial HP
    uint8_t init_lives;    // Initial lives
    uint16_t duration;      // Game duration (seconds)
} payload_game_start_t;

// Game End Payload (4 bytes)
typedef struct {
    uint16_t game_id;      // Game ID
    uint8_t winner;        // Winning team (0=draw)
    uint8_t rank;          // Player rank
    uint16_t score;        // Total score
} payload_game_end_t;

// HP Update Payload (4 bytes)
typedef struct {
    uint8_t player_id;     // Player ID
    uint8_t hp;            // Current HP
    uint8_t lives;         // Remaining lives
    uint8_t status;        // STATUS_*
} payload_hp_update_t;

// Kill Feedback Payload (8 bytes)
typedef struct {
    uint8_t killer_id;     // Who killed
    uint8_t victim_id;    // Who died
    uint8_t hit_zone;      // Zone hit
    uint8_t damage;        // Damage dealt
    uint16_t killer_score; // Killer's new score
    uint16_t victim_score; // Victim's new score
} payload_kill_feedback_t;

// Device Control Payload (4 bytes)
typedef struct {
    uint8_t command;       // Control command
    uint8_t param;         // Parameter
    uint16_t value;         // Additional value
} payload_device_ctrl_t;

// ============================================================================
// Protocol API
// ============================================================================

/**
 * @brief Initialize protocol module
 */
void Protocol_Init(void);

/**
 * @brief Calculate CRC8 checksum
 * @param data Data buffer
 * @param len Length
 * @return CRC8 value
 */
uint8_t Protocol_CalcCRC8(const uint8_t *data, uint16_t len);

/**
 * @brief Validate frame header
 * @param frame Frame to validate
 * @return true if valid
 */
bool Protocol_IsValidFrame(const protocol_frame_t *frame);

/**
 * @brief Pack frame for transmission
 * @param type Message type
 * @param device_id Device ID
 * @param data Payload data
 * @param len Payload length
 * @param output Output buffer
 * @param output_len Output buffer size
 * @return Frame length, or -1 on error
 */
int Protocol_PackFrame(uint8_t type, uint32_t device_id, 
                     const uint8_t *data, uint8_t len,
                     uint8_t *output, uint16_t output_len);

/**
 * @brief Unpack received frame
 * @param data Input data
 * @param len Input length
 * @param frame Output frame
 * @return 0 on success, negative on error
 */
int Protocol_UnpackFrame(const uint8_t *data, uint16_t len, protocol_frame_t *frame);

// ============================================================================
// Convenience Functions
// ============================================================================

/**
 * @brief Send heartbeat
 */
int Protocol_SendHeartbeat(uint32_t device_id, uint8_t battery, int8_t rssi, uint8_t temp);

/**
 * @brief Send register
 */
int Protocol_SendRegister(uint32_t device_id, uint8_t device_type, 
                        uint8_t team_id, uint8_t player_id);

/**
 * @brief Send shot event
 */
int Protocol_SendShot(uint32_t device_id, uint8_t shooter_id, uint8_t team_id,
                    uint8_t weapon_id, uint8_t damage, uint8_t ammo_left);

/**
 * @brief Send hit event
 */
int Protocol_SendHit(uint32_t device_id, uint8_t target_id, uint8_t shooter_id,
                   uint8_t hit_zone, uint8_t damage, uint8_t hp_remain, uint8_t lives_left);

/**
 * @brief Send reload event
 */
int Protocol_SendReload(uint32_t device_id, uint8_t player_id, uint8_t ammo_before);

/**
 * @brief Parse game start message
 */
void Protocol_ParseGameStart(const payload_game_start_t *payload);

/**
 * @brief Parse game end message
 */
void Protocol_ParseGameEnd(const payload_game_end_t *payload);

/**
 * @brief Parse HP update message
 */
void Protocol_ParseHPUpdate(const payload_hp_update_t *payload);

/**
 * @brief Parse kill feedback message
 */
void Protocol_ParseKillFeedback(const payload_kill_feedback_t *payload);

#endif /* __PROTOCOL_H */
