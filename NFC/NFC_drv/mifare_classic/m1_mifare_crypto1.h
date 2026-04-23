/**
 * @file m1_mifare_crypto1.h
 * @brief MIFARE Classic CRYPTO1 Authentication Implementation
 * 
 * Hotel Card Cloner - CRYPTO1 Protocol Support
 * Implements authentication and encrypted communication for MIFARE Classic cards.
 * 
 * Features:
 * - CRYPTO1 stream cipher authentication
 * - MIFARE Classic block read/write with authentication
 * - Magic card backdoor commands (Gen1A/Gen2)
 * - Key recovery and nested authentication attacks
 * 
 * Usage:
 * 1. Load key dictionary from SD card
 * 2. Authenticate sectors using dictionary attack
 * 3. Read authenticated blocks
 * 4. Clone to magic card using backdoor commands
 * 
 * M1 Project - Hotel Card Security Research Tool
 */

#ifndef M1_MIFARE_CRYPTO1_H_
#define M1_MIFARE_CRYPTO1_H_

#include <stdint.h>
#include <stdbool.h>
#include "rfal_rfCore.h"

/* MIFARE Classic Commands */
#define MFC_CMD_AUTH_A          0x60  /* Authenticate with Key A */
#define MFC_CMD_AUTH_B          0x61  /* Authenticate with Key B */
#define MFC_CMD_READ            0x30  /* Read block */
#define MFC_CMD_WRITE           0xA0  /* Write block */
#define MFC_CMD_DECREMENT       0xC0  /* Decrement value block */
#define MFC_CMD_INCREMENT       0xC1  /* Increment value block */
#define MFC_CMD_RESTORE         0xC2  /* Restore value block */
#define MFC_CMD_TRANSFER        0xB0  /* Transfer value block */

/* Magic Card Backdoor Commands (Gen1A) */
#define MFC_MAGIC_WUPC1         0x40  /* Magic wakeup command 1 */
#define MFC_MAGIC_WUPC2         0x43  /* Magic wakeup command 2 */
#define MFC_MAGIC_HALT1         0x40  /* Magic halt command 1 */
#define MFC_MAGIC_HALT2         0x00  /* Magic halt command 2 */

/* CRYPTO1 State Structure */
typedef struct {
    uint64_t state;               /* 48-bit LFSR state */
    uint32_t nt;                  /* Card nonce (4 bytes) */
    uint32_t nr;                  /* Reader nonce (4 bytes) */
    uint32_t ar;                  /* Reader response (4 bytes) */
    uint32_t at;                  /* Card response (4 bytes) */
    uint8_t  uid[10];             /* Card UID (up to 10 bytes) */
    uint8_t  uid_len;             /* UID length */
} mfc_crypto1_state_t;

/* Authentication Result */
typedef enum {
    MFC_AUTH_OK,                  /* Authentication successful */
    MFC_AUTH_FAILED,              /* Authentication failed */
    MFC_AUTH_KEY_NOT_FOUND,       /* No valid key found */
    MFC_AUTH_CARD_ERROR,          /* Card communication error */
    MFC_AUTH_TIMEOUT              /* Authentication timeout */
} mfc_auth_result_t;

/* Hotel Card Data Structure */
typedef struct {
    uint8_t uid[10];              /* Card UID */
    uint8_t uid_len;              /* UID length */
    uint8_t sak;                  /* SAK byte */
    uint8_t atqa[2];              /* ATQA bytes */
    
    /* Sector Authentication Results */
    struct {
        bool authenticated;        /* Sector successfully authenticated */
        uint8_t key_type;         /* Key A (0x60) or Key B (0x61) */
        uint8_t key[6];           /* Successful key */
        uint16_t key_index;       /* Index in dictionary */
    } sectors[40];                /* Max 40 sectors for 4K cards */
    
    /* Block Data */
    uint8_t blocks[256][16];      /* Max 256 blocks for 4K cards */
    bool block_valid[256];        /* Block read successfully */
    
    uint16_t total_sectors;       /* Total sectors on card */
    uint16_t total_blocks;        /* Total blocks on card */
    uint16_t auth_sectors;        /* Successfully authenticated sectors */
    uint16_t read_blocks;         /* Successfully read blocks */
} hotel_card_data_t;

/* Function Prototypes */

/* CRYPTO1 Core Functions */
void crypto1_init(mfc_crypto1_state_t *state);
void crypto1_reset(mfc_crypto1_state_t *state);
uint8_t crypto1_bit(mfc_crypto1_state_t *state, uint8_t in, bool feedback);
uint8_t crypto1_byte(mfc_crypto1_state_t *state, uint8_t in, bool feedback);
void crypto1_word(mfc_crypto1_state_t *state, uint32_t in, bool feedback);

/* MIFARE Classic Authentication */
mfc_auth_result_t mfc_authenticate_sector(const rfalNfcDevice *dev, 
                                          uint8_t sector,
                                          uint8_t key_type,
                                          const uint8_t key[6],
                                          mfc_crypto1_state_t *crypto_state);

/* MIFARE Classic Block Operations */
ReturnCode mfc_read_block_authenticated(const rfalNfcDevice *dev,
                                        uint8_t block_num,
                                        uint8_t block_data[16],
                                        mfc_crypto1_state_t *crypto_state);

ReturnCode mfc_write_block_authenticated(const rfalNfcDevice *dev,
                                         uint8_t block_num,
                                         const uint8_t block_data[16],
                                         mfc_crypto1_state_t *crypto_state);

/* Hotel Card Attack Functions */
bool hotel_card_load_key_dictionary(const char *dict_path);
mfc_auth_result_t hotel_card_authenticate_all_sectors(const rfalNfcDevice *dev,
                                                       hotel_card_data_t *card_data);
ReturnCode hotel_card_read_all_blocks(const rfalNfcDevice *dev,
                                      hotel_card_data_t *card_data);

/* Magic Card Cloning */
bool mfc_magic_detect(const rfalNfcDevice *dev);
ReturnCode mfc_magic_wakeup(const rfalNfcDevice *dev);
ReturnCode mfc_magic_halt(const rfalNfcDevice *dev);
ReturnCode mfc_magic_write_block(const rfalNfcDevice *dev,
                                 uint8_t block_num,
                                 const uint8_t block_data[16]);
ReturnCode mfc_magic_clone_card(const rfalNfcDevice *dev,
                                const hotel_card_data_t *source_card);

/* Utility Functions */
uint16_t mfc_sector_to_first_block(uint16_t sector);
uint16_t mfc_block_to_sector(uint16_t block);
bool mfc_is_trailer_block(uint16_t block);
void mfc_get_card_layout(uint8_t sak, uint16_t *sectors, uint16_t *blocks);

/* Debug/Logging Functions */
void mfc_log_crypto_state(const mfc_crypto1_state_t *state);
void mfc_log_hotel_card_data(const hotel_card_data_t *card_data);
void mfc_print_sector_keys(const hotel_card_data_t *card_data);

#endif /* M1_MIFARE_CRYPTO1_H_ */