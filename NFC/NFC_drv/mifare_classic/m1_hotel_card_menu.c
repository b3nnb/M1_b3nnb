/**
 * @file m1_hotel_card_menu.c
 * @brief Hotel Card Cloner Menu Integration
 * 
 * Integrates hotel card cloner into M1 NFC menu system.
 * Provides user-friendly interface for hotel keycard cloning.
 * 
 * M1 Project - Hotel Card Security Research Tool
 */

#include "m1_hotel_card_menu.h"
#include "m1_hotel_card_cloner.h"
#include "m1_display.h"
#include "m1_nfc.h"
#include "m1_menu.h"
#include "logger.h"

/* Menu States */
typedef enum {
    HOTEL_MENU_IDLE,
    HOTEL_MENU_SCANNING,
    HOTEL_MENU_CLONING,
    HOTEL_MENU_RESULTS,
    HOTEL_MENU_ERROR
} hotel_menu_state_t;

static hotel_menu_state_t g_menu_state = HOTEL_MENU_IDLE;
static hotel_clone_stats_t g_clone_stats;

/*============================================================================*/
/**
 * @brief hotel_card_menu_init - Initialize hotel card menu
 * 
 * @retval None
 */
/*============================================================================*/
void hotel_card_menu_init(void)
{
    g_menu_state = HOTEL_MENU_IDLE;
    hotel_card_cloner_init();
    hotel_card_reset_statistics();
}

/*============================================================================*/
/**
 * @brief hotel_card_menu_deinit - Deinitialize hotel card menu
 * 
 * @retval None
 */
/*============================================================================*/
void hotel_card_menu_deinit(void)
{
    g_menu_state = HOTEL_MENU_IDLE;
    hotel_card_cloner_deinit();
}

/*============================================================================*/
/**
 * @brief hotel_card_menu_create - Create hotel card cloner menu
 * 
 * @param[in] param Menu parameter
 * @retval None
 */
/*============================================================================*/
void hotel_card_menu_create(uint8_t param)
{
    (void)param;
    
    g_menu_state = HOTEL_MENU_SCANNING;
    
    /* Display initial screen */
    m1_display_clear();
    m1_display_print_line(0, "Hotel Card Cloner");
    m1_display_print_line(1, "");
    m1_display_print_line(2, "Place hotel keycard");
    m1_display_print_line(3, "on the M1 reader...");
    m1_display_refresh();
    
    LOG_INFO("Hotel Menu", "Hotel card cloner started");
}

/*============================================================================*/
/**
 * @brief hotel_card_menu_destroy - Destroy hotel card cloner menu
 * 
 * @param[in] param Menu parameter
 * @retval None
 */
/*============================================================================*/
void hotel_card_menu_destroy(uint8_t param)
{
    (void)param;
    
    g_menu_state = HOTEL_MENU_IDLE;
    
    LOG_INFO("Hotel Menu", "Hotel card cloner stopped");
}

/*============================================================================*/
/**
 * @brief hotel_card_menu_update - Update hotel card cloner menu
 * 
 * @param[in] param Menu parameter
 * @retval None
 */
/*============================================================================*/
void hotel_card_menu_update(uint8_t param)
{
    (void)param;
    
    switch (g_menu_state) {
        case HOTEL_MENU_SCANNING:
            hotel_card_menu_handle_scanning();
            break;
            
        case HOTEL_MENU_CLONING:
            hotel_card_menu_handle_cloning();
            break;
            
        case HOTEL_MENU_RESULTS:
            hotel_card_menu_handle_results();
            break;
            
        case HOTEL_MENU_ERROR:
            hotel_card_menu_handle_error();
            break;
            
        default:
            break;
    }
}

/*============================================================================*/
/**
 * @brief hotel_card_menu_message - Handle hotel card cloner menu messages
 * 
 * @retval 0 Continue
 * @retval 1 Exit menu
 */
/*============================================================================*/
int hotel_card_menu_message(void)
{
    /* Check for back button to exit */
    S_M1_Buttons_Status buttons;
    if (m1_get_button_status(&buttons)) {
        if (buttons.event[BUTTON_BACK_KP_ID] == BUTTON_EVENT_CLICK) {
            return 1; /* Exit menu */
        }
        
        /* Handle other buttons based on state */
        if (g_menu_state == HOTEL_MENU_RESULTS) {
            if (buttons.event[BUTTON_OK_KP_ID] == BUTTON_EVENT_CLICK) {
                /* Reset for another clone */
                g_menu_state = HOTEL_MENU_SCANNING;
                hotel_card_menu_create(0);
            }
        }
    }
    
    return 0; /* Continue */
}

/*============================================================================*/
/**
 * @brief hotel_card_menu_handle_scanning - Handle card scanning state
 * 
 * @retval None
 */
/*============================================================================*/
static void hotel_card_menu_handle_scanning(void)
{
    /* Check for NFC card */
    rfalNfcDevice *nfc_device = m1_nfc_get_detected_device();
    
    if (nfc_device && hotel_card_is_valid_mifare_classic(nfc_device)) {
        /* Valid MIFARE Classic card detected */
        g_menu_state = HOTEL_MENU_CLONING;
        
        m1_display_clear();
        m1_display_print_line(0, "Hotel Card Found");
        m1_display_print_line(1, "");
        m1_display_print_line(2, "Analyzing card...");
        m1_display_print_line(3, "Please wait...");
        m1_display_refresh();
        
        LOG_INFO("Hotel Menu", "MIFARE Classic card detected, starting clone");
        
        /* Start cloning process */
        hotel_clone_result_t result = hotel_card_clone_process(nfc_device);
        
        if (result == HOTEL_CLONE_SUCCESS) {
            g_menu_state = HOTEL_MENU_RESULTS;
        } else {
            g_menu_state = HOTEL_MENU_ERROR;
        }
    } else if (nfc_device) {
        /* Wrong card type */
        m1_display_clear();
        m1_display_print_line(0, "Wrong Card Type");
        m1_display_print_line(1, "");
        m1_display_print_line(2, "Need MIFARE Classic");
        m1_display_print_line(3, "hotel keycard");
        m1_display_refresh();
        
        /* Wait for card removal */
        osDelay(2000);
        
        /* Return to scanning */
        hotel_card_menu_create(0);
    }
}

/*============================================================================*/
/**
 * @brief hotel_card_menu_handle_cloning - Handle card cloning state
 * 
 * @retval None
 */
/*============================================================================*/
static void hotel_card_menu_handle_cloning(void)
{
    /* Cloning is handled in hotel_card_menu_handle_scanning */
    /* This state is just a placeholder for progress updates */
    
    /* Update display with progress if needed */
    m1_display_print_line(2, "Cloning in progress...");
    m1_display_refresh();
}

/*============================================================================*/
/**
 * @brief hotel_card_menu_handle_results - Handle results display state
 * 
 * @retval None
 */
/*============================================================================*/
static void hotel_card_menu_handle_results(void)
{
    /* Get cloning statistics */
    hotel_card_get_statistics(&g_clone_stats);
    
    /* Display results */
    m1_display_clear();
    m1_display_print_line(0, "Clone Complete!");
    
    char line2[32];
    snprintf(line2, sizeof(line2), "Sectors: %u auth", g_clone_stats.total_sectors_auth);
    m1_display_print_line(1, line2);
    
    char line3[32];
    snprintf(line3, sizeof(line3), "Blocks: %u read", g_clone_stats.total_blocks_read);
    m1_display_print_line(2, line3);
    
    m1_display_print_line(3, "OK:Again BACK:Exit");
    m1_display_refresh();
}

/*============================================================================*/
/**
 * @brief hotel_card_menu_handle_error - Handle error state
 * 
 * @retval None
 */
/*============================================================================*/
static void hotel_card_menu_handle_error(void)
{
    m1_display_clear();
    m1_display_print_line(0, "Clone Failed");
    m1_display_print_line(1, "");
    m1_display_print_line(2, "Card may be");
    m1_display_print_line(3, "fully protected");
    m1_display_refresh();
    
    /* Auto-return to scanning after delay */
    osDelay(3000);
    g_menu_state = HOTEL_MENU_SCANNING;
    hotel_card_menu_create(0);
}