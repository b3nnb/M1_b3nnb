/**
 * @file m1_hotel_card_cloner.h
 * @brief Hotel Card Cloner Interface
 * 
 * Public interface for hotel keycard cloning functionality.
 * Provides complete workflow from card detection to cloning.
 * 
 * M1 Project - Hotel Card Security Research Tool
 */

#ifndef M1_HOTEL_CARD_CLONER_H_
#define M1_HOTEL_CARD_CLONER_H_

#include <stdint.h>
#include <stdbool.h>
#include "rfal_rfCore.h"
#include "m1_mifare_crypto1.h"

/* Hotel Card Cloner Result Codes */
typedef enum {
    HOTEL_CLONE_SUCCESS,                  /* Operation completed successfully */
    HOTEL_CLONE_ERROR_NO_CARD,           /* No card detected on reader */
    HOTEL_CLONE_ERROR_UNSUPPORTED_CARD,  /* Card type not supported */
    HOTEL_CLONE_ERROR_NO_KEYS,           /* No authentication keys found */
    HOTEL_CLONE_ERROR_READ_FAILED,       /* Block read operations failed */
    HOTEL_CLONE_ERROR_MAGIC_CARD,        /* Magic card operation failed */
    HOTEL_CLONE_ERROR_FILE_IO,           /* File save/load error */
    HOTEL_CLONE_ERROR_MEMORY,            /* Memory allocation error */
    HOTEL_CLONE_ERROR_TIMEOUT,           /* Operation timeout */
    HOTEL_CLONE_ERROR_GENERIC            /* Generic error */
} hotel_clone_result_t;

/* Hotel Card Cloner Statistics */
typedef struct {
    uint16_t total_cards_processed;       /* Total hotel cards analyzed */
    uint16_t successful_clones;           /* Successful clones completed */
    uint16_t partial_clones;             /* Partial data recovered */
    uint32_t total_sectors_auth;         /* Total sectors authenticated */
    uint32_t total_blocks_read;          /* Total blocks read */
    uint16_t unique_keys_found;          /* Unique keys discovered */
} hotel_clone_stats_t;

/* Function Prototypes */

/* Initialization and Setup */
bool hotel_card_cloner_init(void);
void hotel_card_cloner_deinit(void);

/* Main Cloning Process */
hotel_clone_result_t hotel_card_clone_process(const rfalNfcDevice *nfc_device);

/* Card Analysis */
hotel_clone_result_t hotel_card_analyze_structure(const rfalNfcDevice *nfc_device);
hotel_clone_result_t hotel_card_authenticate_all_sectors(const rfalNfcDevice *nfc_device);
hotel_clone_result_t hotel_card_read_all_authenticated_blocks(const rfalNfcDevice *nfc_device);

/* Low-level Block Operations */
ReturnCode hotel_card_read_block_unauth(const rfalNfcDevice *nfc_device,
                                        uint8_t block_num,
                                        uint8_t block_data[16]);

/* Magic Card Operations */
hotel_clone_result_t hotel_card_clone_to_magic(const rfalNfcDevice *magic_card);
bool hotel_card_detect_magic_card(const rfalNfcDevice *nfc_device);

/* File Operations */
bool hotel_card_save_to_file(const char *filename);
bool hotel_card_load_from_file(const char *filename);
bool hotel_card_load_key_dictionary(const char *dict_path);

/* UI and Display */
void hotel_card_display_clone_results(void);
void hotel_card_display_progress(const char *operation, uint16_t current, uint16_t total);

/* Statistics and Logging */
void hotel_card_get_statistics(hotel_clone_stats_t *stats);
void hotel_card_reset_statistics(void);
void hotel_card_log_sector_keys(void);

/* Utility Functions */
const char* hotel_clone_result_to_string(hotel_clone_result_t result);
bool hotel_card_is_valid_mifare_classic(const rfalNfcDevice *nfc_device);

#endif /* M1_HOTEL_CARD_CLONER_H_ */