/**
 * @file m1_hotel_card_menu.h
 * @brief Hotel Card Cloner Menu Interface
 * 
 * Menu system integration for hotel card cloner functionality.
 * 
 * M1 Project - Hotel Card Security Research Tool
 */

#ifndef M1_HOTEL_CARD_MENU_H_
#define M1_HOTEL_CARD_MENU_H_

#include <stdint.h>

/* Menu Function Prototypes */
void hotel_card_menu_init(void);
void hotel_card_menu_deinit(void);
void hotel_card_menu_create(uint8_t param);
void hotel_card_menu_destroy(uint8_t param);
void hotel_card_menu_update(uint8_t param);
int hotel_card_menu_message(void);

/* Internal State Handlers */
static void hotel_card_menu_handle_scanning(void);
static void hotel_card_menu_handle_cloning(void);
static void hotel_card_menu_handle_results(void);
static void hotel_card_menu_handle_error(void);

#endif /* M1_HOTEL_CARD_MENU_H_ */