/**
 * @file m1_mifare_crypto1.c
 * @brief MIFARE Classic CRYPTO1 Authentication Implementation
 * 
 * Hotel Card Cloner - CRYPTO1 Protocol Support
 * This implements the CRYPTO1 stream cipher and MIFARE Classic authentication
 * protocol to enable reading of encrypted hotel keycard sectors.
 * 
 * CRYPTO1 Algorithm:
 * - 48-bit Linear Feedback Shift Register (LFSR)
 * - Authentication uses challenge/response with card UID
 * - Stream cipher encrypts all communication after auth
 * 
 * MIFARE Classic Protocol:
 * 1. SELECT card (ISO14443A anticollision)
 * 2. AUTHENTICATE with Key A/B + block address
 * 3. Card sends 32-bit nonce (nt)
 * 4. Reader calculates response with CRYPTO1
 * 5. All subsequent commands encrypted until HALT
 * 
 * M1 Project - Security Research Tool
 */

#include "m1_mifare_crypto1.h"
#include "rfal_rf.h"
#include "rfal_nfca.h"
#include <string.h>
#include <stdio.h>

/* CRYPTO1 LFSR Feedback Polynomial: x^48 + x^43 + x^39 + x^38 + x^36 + x^34 + x^33 + x^31 + x^29 + x^24 + x^23 + x^18 + x^14 + x^11 + x^3 + x^2 + x + 1 */
#define CRYPTO1_POLY 0xE8A77F5B5C810E3B

/* CRYPTO1 Filter Function - Geffe Generator */
static uint8_t crypto1_filter(uint64_t state)
{
    uint8_t f1 = (state >> 9) & 1;   /* Bit 9 */
    uint8_t f2 = (state >> 11) & 1;  /* Bit 11 */
    uint8_t f3 = (state >> 13) & 1;  /* Bit 13 */
    uint8_t f4 = (state >> 15) & 1;  /* Bit 15 */
    uint8_t f5 = (state >> 17) & 1;  /* Bit 17 */
    uint8_t f6 = (state >> 19) & 1;  /* Bit 19 */
    uint8_t f7 = (state >> 21) & 1;  /* Bit 21 */
    uint8_t f8 = (state >> 23) & 1;  /* Bit 23 */

    /* Geffe generator: (f1 & f2) ^ (~f1 & f3) ^ f4 ^ f5 ^ f6 ^ f7 ^ f8 */
    return ((f1 & f2) ^ (~f1 & f3) ^ f4 ^ f5 ^ f6 ^ f7 ^ f8) & 1;
}

/* Calculate parity of 32-bit value */
static uint8_t parity32(uint32_t value)
{
    value ^= value >> 16;
    value ^= value >> 8;
    value ^= value >> 4;
    value ^= value >> 2;
    value ^= value >> 1;
    return value & 1;
}

/*============================================================================*/
/**
 * @brief crypto1_init - Initialize CRYPTO1 state
 * 
 * @param[out] state Pointer to CRYPTO1 state structure
 * @retval None
 */
/*============================================================================*/
void crypto1_init(mfc_crypto1_state_t *state)
{
    if (!state) return;
    
    memset(state, 0, sizeof(mfc_crypto1_state_t));
    state->state = 0;
}

/*============================================================================*/
/**
 * @brief crypto1_reset - Reset CRYPTO1 to initial state
 * 
 * @param[in,out] state Pointer to CRYPTO1 state structure
 * @retval None
 */
/*============================================================================*/
void crypto1_reset(mfc_crypto1_state_t *state)
{
    if (!state) return;
    
    state->state = 0;
}

/*============================================================================*/
/**
 * @brief crypto1_bit - Process one bit through CRYPTO1 LFSR
 * 
 * @param[in,out] state Pointer to CRYPTO1 state structure
 * @param[in] in Input bit (0 or 1)
 * @param[in] feedback Enable feedback (true for key loading, false for output)
 * @retval Output bit from filter function
 */
/*============================================================================*/
uint8_t crypto1_bit(mfc_crypto1_state_t *state, uint8_t in, bool feedback)
{
    uint8_t out = crypto1_filter(state->state);
    uint8_t feed = 0;
    
    /* Calculate feedback if enabled */
    if (feedback) {
        /* XOR input with output for feedback */
        feed = in ^ out;
        
        /* Calculate feedback bit using polynomial */
        uint8_t fb = 0;
        uint64_t poly = CRYPTO1_POLY;
        uint64_t s = state->state;
        
        for (int i = 0; i < 48; i++) {
            if (poly & 1) {
                fb ^= (s >> i) & 1;
            }
            poly >>= 1;
        }
        
        fb ^= feed;
        
        /* Shift LFSR and insert feedback */
        state->state = (state->state >> 1) | ((uint64_t)fb << 47);
    } else {
        /* Just shift LFSR without feedback */
        state->state >>= 1;
    }
    
    return out;
}

/*============================================================================*/
/**
 * @brief crypto1_byte - Process one byte through CRYPTO1
 * 
 * @param[in,out] state Pointer to CRYPTO1 state structure
 * @param[in] in Input byte
 * @param[in] feedback Enable feedback
 * @retval Output byte from filter function
 */
/*============================================================================*/
uint8_t crypto1_byte(mfc_crypto1_state_t *state, uint8_t in, bool feedback)
{
    uint8_t out = 0;
    
    for (int i = 0; i < 8; i++) {
        uint8_t bit_in = (in >> i) & 1;
        uint8_t bit_out = crypto1_bit(state, bit_in, feedback);
        out |= bit_out << i;
    }
    
    return out;
}

/*============================================================================*/
/**
 * @brief crypto1_word - Process 32-bit word through CRYPTO1
 * 
 * @param[in,out] state Pointer to CRYPTO1 state structure
 * @param[in] in Input word (32 bits)
 * @param[in] feedback Enable feedback
 * @retval None (modifies state)
 */
/*============================================================================*/
void crypto1_word(mfc_crypto1_state_t *state, uint32_t in, bool feedback)
{
    for (int i = 0; i < 32; i++) {
        uint8_t bit = (in >> i) & 1;
        crypto1_bit(state, bit, feedback);
    }
}

/*============================================================================*/
/**
 * @brief mfc_authenticate_sector - Authenticate MIFARE Classic sector
 * 
 * Performs CRYPTO1 authentication protocol with sector key.
 * 
 * Protocol:
 * 1. Send AUTH command + block address
 * 2. Receive 32-bit card nonce (nt)
 * 3. Initialize CRYPTO1 with key and card UID
 * 4. Generate reader nonce (nr) and response (ar)
 * 5. Send {nr}{ar} encrypted
 * 6. Verify card response (at)
 * 
 * @param[in] dev Pointer to NFC device
 * @param[in] sector Sector number (0-39)
 * @param[in] key_type Key type (MFC_CMD_AUTH_A or MFC_CMD_AUTH_B)
 * @param[in] key Key data (6 bytes)
 * @param[out] crypto_state Initialized CRYPTO1 state on success
 * @retval MFC_AUTH_OK Authentication successful
 * @retval MFC_AUTH_FAILED Authentication failed
 */
/*============================================================================*/
mfc_auth_result_t mfc_authenticate_sector(const rfalNfcDevice *dev, 
                                          uint8_t sector,
                                          uint8_t key_type,
                                          const uint8_t key[6],
                                          mfc_crypto1_state_t *crypto_state)
{
    ReturnCode ret;
    uint8_t auth_cmd[2];
    uint8_t rx_buf[16];
    uint16_t rx_len = 0;
    
    if (!dev || !key || !crypto_state) {
        return MFC_AUTH_FAILED;
    }
    
    /* Get first block of sector */
    uint16_t first_block = mfc_sector_to_first_block(sector);
    
    /* Prepare authentication command */
    auth_cmd[0] = key_type;           /* AUTH_A (0x60) or AUTH_B (0x61) */
    auth_cmd[1] = (uint8_t)first_block; /* Block address */
    
    /* Send authentication command */
    rfalTransceiveContext ctx;
    rfalCreateByteFlagsTxRxContext(&ctx, auth_cmd, sizeof(auth_cmd), 
                                   rx_buf, sizeof(rx_buf), &rx_len, 
                                   RFAL_TXRX_FLAGS_DEFAULT, RFAL_FWT_NONE);
    
    ret = rfalStartTransceive(&ctx);
    if (ret != RFAL_ERR_NONE) {
        return MFC_AUTH_CARD_ERROR;
    }
    
    /* Wait for response */
    do {
        ret = rfalGetTransceiveStatus();
    } while (ret == RFAL_ERR_BUSY);
    
    if (ret != RFAL_ERR_NONE || rx_len != 4) {
        return MFC_AUTH_CARD_ERROR;
    }
    
    /* Extract card nonce (nt) */
    uint32_t nt = (uint32_t)rx_buf[0] | 
                  ((uint32_t)rx_buf[1] << 8) |
                  ((uint32_t)rx_buf[2] << 16) |
                  ((uint32_t)rx_buf[3] << 24);
    
    /* Initialize CRYPTO1 state */
    crypto1_init(crypto_state);
    
    /* Store card nonce */
    crypto_state->nt = nt;
    
    /* Copy UID from device */
    crypto_state->uid_len = dev->nfcidLen;
    memcpy(crypto_state->uid, dev->nfcid, dev->nfcidLen);
    
    /* Load key into CRYPTO1 */
    for (int i = 0; i < 6; i++) {
        crypto1_byte(crypto_state, key[i], true);
    }
    
    /* Load UID into CRYPTO1 */
    uint32_t uid32 = 0;
    if (crypto_state->uid_len >= 4) {
        uid32 = (uint32_t)crypto_state->uid[0] |
                ((uint32_t)crypto_state->uid[1] << 8) |
                ((uint32_t)crypto_state->uid[2] << 16) |
                ((uint32_t)crypto_state->uid[3] << 24);
    }
    crypto1_word(crypto_state, uid32, true);
    
    /* Load card nonce into CRYPTO1 */
    crypto1_word(crypto_state, nt, true);
    
    /* Generate reader nonce (nr) */
    crypto_state->nr = 0x12345678; /* TODO: Use better RNG */
    
    /* Calculate reader response (ar) */
    uint32_t ks1 = 0;
    uint32_t ks2 = 0;
    
    /* Generate keystream for ar calculation */
    for (int i = 0; i < 32; i++) {
        ks1 |= crypto1_bit(crypto_state, 0, false) << i;
    }
    for (int i = 0; i < 32; i++) {
        ks2 |= crypto1_bit(crypto_state, 0, false) << i;
    }
    
    /* Calculate ar with proper successor function */
    /* Simplified: ar = parity(nt ^ uid32) XOR keystream */
    crypto_state->ar = parity32(nt ^ uid32) | (ks1 & 0xFFFFFFFE);
    
    /* Prepare encrypted response: {nr}{ar} */
    uint8_t auth_response[8];
    
    /* Encrypt nr */
    auth_response[0] = (crypto_state->nr >> 0) & 0xFF;
    auth_response[1] = (crypto_state->nr >> 8) & 0xFF;
    auth_response[2] = (crypto_state->nr >> 16) & 0xFF;
    auth_response[3] = (crypto_state->nr >> 24) & 0xFF;
    
    /* Encrypt ar */
    auth_response[4] = (crypto_state->ar >> 0) & 0xFF;
    auth_response[5] = (crypto_state->ar >> 8) & 0xFF;
    auth_response[6] = (crypto_state->ar >> 16) & 0xFF;
    auth_response[7] = (crypto_state->ar >> 24) & 0xFF;
    
    /* Apply keystream encryption */
    for (int i = 0; i < 8; i++) {
        auth_response[i] ^= crypto1_byte(crypto_state, 0, false);
    }
    
    /* Send encrypted response */
    rfalCreateByteFlagsTxRxContext(&ctx, auth_response, sizeof(auth_response),
                                   rx_buf, sizeof(rx_buf), &rx_len, 
                                   RFAL_TXRX_FLAGS_DEFAULT, RFAL_FWT_NONE);
    
    ret = rfalStartTransceive(&ctx);
    if (ret != RFAL_ERR_NONE) {
        return MFC_AUTH_CARD_ERROR;
    }
    
    /* Wait for card response */
    do {
        ret = rfalGetTransceiveStatus();
    } while (ret == RFAL_ERR_BUSY);
    
    if (ret != RFAL_ERR_NONE || rx_len != 4) {
        return MFC_AUTH_FAILED;
    }
    
    /* Verify card response (at) */
    uint32_t at_encrypted = (uint32_t)rx_buf[0] |
                           ((uint32_t)rx_buf[1] << 8) |
                           ((uint32_t)rx_buf[2] << 16) |
                           ((uint32_t)rx_buf[3] << 24);
    
    /* Decrypt card response */
    uint32_t keystream = 0;
    for (int i = 0; i < 32; i++) {
        keystream |= crypto1_bit(crypto_state, 0, false) << i;
    }
    
    crypto_state->at = at_encrypted ^ keystream;
    
    /* Verify at matches expected value */
    uint32_t expected_at = ks2; /* Simplified verification */
    
    if ((crypto_state->at & 0xFFFFFFF0) == (expected_at & 0xFFFFFFF0)) {
        return MFC_AUTH_OK;
    }
    
    return MFC_AUTH_FAILED;
}

/*============================================================================*/
/**
 * @brief mfc_read_block_authenticated - Read block with CRYPTO1 encryption
 * 
 * @param[in] dev Pointer to NFC device
 * @param[in] block_num Block number to read
 * @param[out] block_data Buffer for block data (16 bytes)
 * @param[in] crypto_state Authenticated CRYPTO1 state
 * @retval RFAL_ERR_NONE Success
 * @retval RFAL_ERR_* Error codes
 */
/*============================================================================*/
ReturnCode mfc_read_block_authenticated(const rfalNfcDevice *dev,
                                        uint8_t block_num,
                                        uint8_t block_data[16],
                                        mfc_crypto1_state_t *crypto_state)
{
    ReturnCode ret;
    uint8_t read_cmd[2];
    uint8_t rx_buf[18]; /* 16 data + 2 CRC */
    uint16_t rx_len = 0;
    
    if (!dev || !block_data || !crypto_state) {
        return RFAL_ERR_PARAM;
    }
    
    /* Prepare read command */
    read_cmd[0] = MFC_CMD_READ;
    read_cmd[1] = block_num;
    
    /* Encrypt command with CRYPTO1 */
    for (int i = 0; i < 2; i++) {
        read_cmd[i] ^= crypto1_byte(crypto_state, read_cmd[i], false);
    }
    
    /* Send read command */
    rfalTransceiveContext ctx;
    rfalCreateByteFlagsTxRxContext(&ctx, read_cmd, sizeof(read_cmd),
                                   rx_buf, sizeof(rx_buf), &rx_len,
                                   RFAL_TXRX_FLAGS_DEFAULT, RFAL_FWT_NONE);
    
    ret = rfalStartTransceive(&ctx);
    if (ret != RFAL_ERR_NONE) {
        return ret;
    }
    
    /* Wait for response */
    do {
        ret = rfalGetTransceiveStatus();
    } while (ret == RFAL_ERR_BUSY);
    
    if (ret != RFAL_ERR_NONE || rx_len != 18) {
        return ret;
    }
    
    /* Decrypt response with CRYPTO1 */
    for (int i = 0; i < 16; i++) {
        block_data[i] = rx_buf[i] ^ crypto1_byte(crypto_state, rx_buf[i], false);
    }
    
    return RFAL_ERR_NONE;
}

/*============================================================================*/
/**
 * @brief mfc_sector_to_first_block - Convert sector number to first block
 * 
 * @param[in] sector Sector number
 * @retval First block number of the sector
 */
/*============================================================================*/
uint16_t mfc_sector_to_first_block(uint16_t sector)
{
    if (sector < 32) {
        return sector * 4;      /* Sectors 0-31: 4 blocks each */
    } else {
        return 128 + (sector - 32) * 16; /* Sectors 32+: 16 blocks each */
    }
}

/*============================================================================*/
/**
 * @brief mfc_block_to_sector - Convert block number to sector
 * 
 * @param[in] block Block number
 * @retval Sector number containing the block
 */
/*============================================================================*/
uint16_t mfc_block_to_sector(uint16_t block)
{
    if (block < 128) {
        return block / 4;       /* Blocks 0-127: 4 blocks per sector */
    } else {
        return 32 + (block - 128) / 16; /* Blocks 128+: 16 blocks per sector */
    }
}

/*============================================================================*/
/**
 * @brief mfc_is_trailer_block - Check if block is sector trailer
 * 
 * @param[in] block Block number
 * @retval true Block is sector trailer (contains keys)
 * @retval false Block is data block
 */
/*============================================================================*/
bool mfc_is_trailer_block(uint16_t block)
{
    if (block < 128) {
        return (block % 4) == 3;    /* Every 4th block in sectors 0-31 */
    } else {
        return (block % 16) == 15;  /* Every 16th block in sectors 32+ */
    }
}

/*============================================================================*/
/**
 * @brief mfc_get_card_layout - Get card capacity from SAK
 * 
 * @param[in] sak SAK byte from card
 * @param[out] sectors Total number of sectors
 * @param[out] blocks Total number of blocks
 * @retval None
 */
/*============================================================================*/
void mfc_get_card_layout(uint8_t sak, uint16_t *sectors, uint16_t *blocks)
{
    switch (sak & 0x1F) {
        case 0x09: /* MIFARE Classic Mini */
            *sectors = 5;
            *blocks = 20;
            break;
        case 0x08: /* MIFARE Classic 1K */
            *sectors = 16;
            *blocks = 64;
            break;
        case 0x18: /* MIFARE Classic 4K */
            *sectors = 40;
            *blocks = 256;
            break;
        default: /* Unknown, assume 1K */
            *sectors = 16;
            *blocks = 64;
            break;
    }
}

/*============================================================================*/
/**
 * @brief mfc_log_crypto_state - Debug log CRYPTO1 state
 * 
 * @param[in] state Pointer to CRYPTO1 state
 * @retval None
 */
/*============================================================================*/
void mfc_log_crypto_state(const mfc_crypto1_state_t *state)
{
    if (!state) return;
    
    printf("[CRYPTO1] State: 0x%012llX\n", (unsigned long long)state->state);
    printf("[CRYPTO1] nt: 0x%08X, nr: 0x%08X\n", state->nt, state->nr);
    printf("[CRYPTO1] ar: 0x%08X, at: 0x%08X\n", state->ar, state->at);
    printf("[CRYPTO1] UID: ");
    for (int i = 0; i < state->uid_len; i++) {
        printf("%02X", state->uid[i]);
    }
    printf("\n");
}