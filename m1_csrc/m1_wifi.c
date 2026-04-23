/* See COPYING.txt for license details. */

/*
*
* m1_wifi.h
*
* Library for M1 Wifi
*
* M1 Project
*
*/

/*************************** I N C L U D E S **********************************/

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include "stm32h5xx_hal.h"
#include "main.h"
#include "m1_wifi.h"
#include "m1_esp32_hal.h"
//#include "control.h"
#include "ctrl_api.h"
#include "esp_app_main.h"

/*************************** D E F I N E S ************************************/

#define M1_LOGDB_TAG	"Wifi"

#define M1_WIFI_AP_SCANNING_TIME	30 // seconds

#define M1_GUI_ROW_SPACING			1

//************************** S T R U C T U R E S *******************************

/***************************** V A R I A B L E S ******************************/

static uint16_t current_ap_selection = 0; // Currently selected AP index


/********************* F U N C T I O N   P R O T O T Y P E S ******************/

void menu_wifi_init(void);
void menu_wifi_exit(void);

void menu_wifi_init(void);
void wifi_scan_ap(void);
void wifi_config(void);
void wifi_connect_to_selected_ap(ctrl_cmd_t *app_req);
uint8_t wifi_input_password(char *password, uint8_t max_len);
void wifi_start_file_server(void);
void wifi_show_ap_details(ctrl_cmd_t *app_req, uint16_t selection);

// WiFi Configuration sub-menu functions
void wifi_config_init(void);
void wifi_saved_networks(void);
void wifi_connect_network(void);
void wifi_scan_by_ssid(void);
void wifi_file_server_config(void);

static uint16_t wifi_ap_list_print(ctrl_cmd_t *app_resp, bool up_dir, uint16_t *current_selection);
static uint8_t wifi_ap_list_validation(ctrl_cmd_t *app_resp);

/*************** F U N C T I O N   I M P L E M E N T A T I O N ****************/

/*============================================================================*/
/**
  * @brief
  * @param
  * @retval
  */
/*============================================================================*/
void menu_wifi_init(void)
{
	;
} // void menu_wifi_init(void)



/*============================================================================*/
/**
  * @brief
  * @param
  * @retval
  */
/*============================================================================*/
void  menu_wifi_exit(void)
{
	;
} // void  menu_wifi_exit(void)



/*============================================================================*/
/**
  * @brief Scans for wifi access point list
  * @param
  * @retval
  */
/*============================================================================*/
void wifi_scan_ap(void)
{
	S_M1_Buttons_Status this_button_status;
	S_M1_Main_Q_t q_item;
	BaseType_t ret;
	ctrl_cmd_t app_req = CTRL_CMD_DEFAULT_REQ();
	uint16_t list_count;

    /* Graphic work starts here */
	u8g2_SetFont(&m1_u8g2, M1_DISP_MAIN_MENU_FONT_N);
	if ( !m1_esp32_get_init_status() )
	{
		m1_esp32_init();
		if ( !get_esp32_main_init_status() )
			esp32_main_init();
		m1_u8g2_firstpage();
		u8g2_DrawStr(&m1_u8g2, 6, 15, "Initializing...");
		u8g2_DrawXBMP(&m1_u8g2, M1_LCD_DISPLAY_WIDTH/2 - 18/2, M1_LCD_DISPLAY_HEIGHT/2 - 2, 18, 32, hourglass_18x32);
		m1_u8g2_nextpage();
	}

	list_count = 0;

	m1_u8g2_firstpage();
	if ( get_esp32_main_init_status() )
	{
		u8g2_DrawStr(&m1_u8g2, 6, 15, "Scanning AP...");
		u8g2_DrawXBMP(&m1_u8g2, M1_LCD_DISPLAY_WIDTH/2 - 18/2, M1_LCD_DISPLAY_HEIGHT/2 - 2, 18, 32, hourglass_18x32);
		m1_u8g2_nextpage();

		// implemented synchronous
		app_req.cmd_timeout_sec = M1_WIFI_AP_SCANNING_TIME; //DEFAULT_CTRL_RESP_TIMEOUT //30 sec
		app_req.msg_id = CTRL_RESP_GET_AP_SCAN_LIST;
		ret = wifi_ap_scan_list(&app_req);
		ret = wifi_ap_list_validation(&app_req);
		if ( ret )
		{
			list_count = wifi_ap_list_print(&app_req, true, &current_ap_selection);
		} // if ( ret )
		else
		{
			u8g2_SetDrawColor(&m1_u8g2, M1_DISP_DRAW_COLOR_BG);
			u8g2_DrawBox(&m1_u8g2, M1_LCD_DISPLAY_WIDTH/2 - 18/2, M1_LCD_DISPLAY_HEIGHT/2 - 2, 18, 32); // Clear old image
			u8g2_SetDrawColor(&m1_u8g2, M1_DISP_DRAW_COLOR_TXT);
			u8g2_DrawXBMP(&m1_u8g2, M1_LCD_DISPLAY_WIDTH/2 - 32/2, M1_LCD_DISPLAY_HEIGHT/2 - 2, 32, 32, wifi_error_32x32);
			u8g2_DrawStr(&m1_u8g2, 6, 15 + M1_GUI_ROW_SPACING + M1_GUI_FONT_HEIGHT, "Failed. Let retry!");
			m1_u8g2_nextpage();
			// Reset the ESP module
			esp32_disable();
			m1_hard_delay(1);
			esp32_enable();
			/* stop spi transactions short time to avoid slave sync issues */
			m1_hard_delay(200);
		}
	} // if ( get_esp32_main_init_status() )
	else
	{
		u8g2_DrawStr(&m1_u8g2, 6, 15 + M1_GUI_ROW_SPACING + M1_GUI_FONT_HEIGHT, "ESP32 not ready!");
		m1_u8g2_nextpage();
	}
	// mode declared in control.c should be set to MODE_STATION after M1 has been connected to a Wifi network
	//mode |= MODE_STATION;

	while (1 ) // Main loop of this task
	{
		ret = xQueueReceive(main_q_hdl, &q_item, portMAX_DELAY);
		if (ret==pdTRUE)
		{
			if ( q_item.q_evt_type==Q_EVENT_KEYPAD )
			{
				// Notification is only sent to this task when there's any button activity,
				// so it doesn't need to wait when reading the event from the queue
				ret = xQueueReceive(button_events_q_hdl, &this_button_status, 0);
				if ( this_button_status.event[BUTTON_BACK_KP_ID]==BUTTON_EVENT_CLICK ) // user wants to exit?
				{
					; // Do extra tasks here if needed
					if (app_req.u.wifi_ap_scan.out_list != NULL)
					{
						free(app_req.u.wifi_ap_scan.out_list);
					}
					wifi_ap_list_print(NULL, false, NULL);

					xQueueReset(main_q_hdl); // Reset main q before return
					m1_esp32_deinit();
					break; // Exit and return to the calling task (subfunc_handler_task)
				} // if ( m1_buttons_status[BUTTON_BACK_KP_ID]==BUTTON_EVENT_CLICK )
				else if ( this_button_status.event[BUTTON_UP_KP_ID]==BUTTON_EVENT_CLICK ) // go up?
				{
					if ( list_count )
					wifi_ap_list_print(&app_req, true, &current_ap_selection);
				}
				else if ( this_button_status.event[BUTTON_DOWN_KP_ID]==BUTTON_EVENT_CLICK ) // go down?
				{
					if ( list_count )
					wifi_ap_list_print(&app_req, false, &current_ap_selection);
				}
				else if ( this_button_status.event[BUTTON_OK_KP_ID]==BUTTON_EVENT_CLICK ) // Show details?
				{
					if ( list_count )
					{
						wifi_show_ap_details(&app_req, current_ap_selection);
						// Details shown, redraw list when user returns  
						list_count = wifi_ap_list_print(&app_req, true, &current_ap_selection);
					}
				}
			} // if ( q_item.q_evt_type==Q_EVENT_KEYPAD )
			else
			{
				; // Do other things for this task
			}
		} // if (ret==pdTRUE)
	} // while (1 ) // Main loop of this task

} // void wifi_scan_ap(void)



/*============================================================================*/
/**
  * @brief Displays all scanned AP list.
  * @param app_resp - Response with AP scan data
  * @param up_dir - Navigation direction (true = up, false = down)
  * @param current_selection - Pointer to current selection index
  * @retval Number of APs found
  */
/*============================================================================*/
static uint16_t wifi_ap_list_print(ctrl_cmd_t *app_resp, bool up_dir, uint16_t *current_selection)
{
	static uint16_t i;
	static wifi_ap_scan_list_t *w_scan_p;
	static wifi_scanlist_t *list;
	static bool init_done = false;
	char prn_msg[25];
	uint8_t y_offset;

	if ( !app_resp && !up_dir && !current_selection ) // reset condition?
	{
		init_done = false;
		return 0;
	} // if ( !app_resp && !up_dir )

	if ( !init_done )
	{
		init_done = true;
		w_scan_p = &app_resp->u.wifi_ap_scan;
		list = w_scan_p->out_list;

		if (!w_scan_p->count)
		{
			strcpy(prn_msg, "No AP found!");
			M1_LOG_I(M1_LOGDB_TAG, "No AP found\n\r");
			init_done = false;
		}
		else if (!list)
		{
			strcpy(prn_msg, "Try again!");
			M1_LOG_I(M1_LOGDB_TAG, "Failed to get scanned AP list\n\r");
			init_done = false;
		}
		else
		{
			M1_LOG_I(M1_LOGDB_TAG, "Number of available APs is %d\n\r", w_scan_p->count);
		}

		if ( !init_done )
		{
			u8g2_DrawStr(&m1_u8g2, 6, 25 + M1_GUI_ROW_SPACING + M1_GUI_FONT_HEIGHT, prn_msg);
			m1_u8g2_nextpage(); // Update display RAM
			return 0;
		}
		// Display first AP in the list
		i = 0;
		if (current_selection) *current_selection = 0;
		up_dir = true; // Overwrite the up_dir for the AP to be displayed for the first time
	} // if ( !init_done )

	if ( up_dir )
	{
		if ( i )
			i--;
		else
			i = w_scan_p->count-1; // roll over
	}
	else
	{
		i++;
		if ( i >= w_scan_p->count )
			i = 0; // roll over
	}

	if (current_selection) *current_selection = i; // Update current selection

	m1_u8g2_firstpage();
	u8g2_DrawXBMP(&m1_u8g2, 0, 0, 128, 14, m1_frame_128_14);
	u8g2_DrawStr(&m1_u8g2, 2, M1_GUI_ROW_SPACING + M1_GUI_FONT_HEIGHT, "Total AP:");

	sprintf(prn_msg, "%d", w_scan_p->count);
	u8g2_DrawStr(&m1_u8g2, 2 + strlen("Total AP: ")*M1_GUI_FONT_WIDTH + 2, M1_GUI_ROW_SPACING + M1_GUI_FONT_HEIGHT, prn_msg);

	sprintf(prn_msg, "%d/%d", i + 1, w_scan_p->count); // Current AP
	u8g2_DrawStr(&m1_u8g2, M1_LCD_DISPLAY_WIDTH - 6*M1_GUI_FONT_WIDTH, M1_GUI_ROW_SPACING + M1_GUI_FONT_HEIGHT, prn_msg);

	y_offset = 14 + M1_GUI_FONT_HEIGHT - 1;
	// Draw text
	if ( list[i].ssid[0]==0x00 ) // Hidden SSID?
		strcpy(prn_msg, "*hidden*");
	else
		strncpy(prn_msg, (const char*)list[i].ssid, M1_LCD_DISPLAY_WIDTH/M1_GUI_FONT_WIDTH);
	u8g2_DrawStr(&m1_u8g2, 2, y_offset, prn_msg);
	y_offset += M1_GUI_FONT_HEIGHT;
	u8g2_DrawStr(&m1_u8g2, 2, y_offset, list[i].bssid);
	y_offset += M1_GUI_FONT_HEIGHT + M1_GUI_ROW_SPACING;
	sprintf(prn_msg, "RSSI: %ddBm", list[i].rssi);
	u8g2_DrawStr(&m1_u8g2, 2, y_offset, prn_msg);
	y_offset += M1_GUI_FONT_HEIGHT;
	sprintf(prn_msg, "Channel: %d", list[i].channel);
	u8g2_DrawStr(&m1_u8g2, 2, y_offset, prn_msg);
	y_offset += M1_GUI_FONT_HEIGHT;
	sprintf(prn_msg, "Auth mode: %d", list[i].encryption_mode);
	u8g2_DrawStr(&m1_u8g2, 2, y_offset, prn_msg);

	m1_u8g2_nextpage(); // Update display RAM

	M1_LOG_D(M1_LOGDB_TAG, "%d) ssid \"%s\" bssid \"%s\" rssi \"%d\" channel \"%d\" auth mode \"%d\" \n\r",\
						i, list[i].ssid, list[i].bssid, list[i].rssi,
						list[i].channel, list[i].encryption_mode);

	return w_scan_p->count;
} // static uint16_t wifi_ap_list_print(ctrl_cmd_t *app_resp, bool up_dir)



/*============================================================================*/
/**
  * @brief Validates the AP list.
  * @param
  * @retval
  */
/*============================================================================*/
static uint8_t wifi_ap_list_validation(ctrl_cmd_t *app_resp)
{
	if (!app_resp || (app_resp->msg_type != CTRL_RESP))
	{
		if (app_resp)
			M1_LOG_I(M1_LOGDB_TAG, "Msg type is not response[%u]\n\r", app_resp->msg_type);
		return false;
	}
	if (app_resp->resp_event_status != SUCCESS)
	{
		//process_failed_responses(app_resp);
		return false;
	}
	if (app_resp->msg_id != CTRL_RESP_GET_AP_SCAN_LIST)
	{
		M1_LOG_I(M1_LOGDB_TAG, "Invalid Response[%u] to parse\n\r", app_resp->msg_id);
		return false;
	}

	return true;
} // static uint8_t wifi_ap_list_validation(ctrl_cmd_t *app_resp)


/*============================================================================*/
/**
  * @brief WiFi configuration menu initializer
  * @param None
  * @retval None
  */
/*============================================================================*/
void wifi_config_init(void)
{
	// This function is called when entering the WiFi Config menu
	// The actual menu navigation is handled by the menu system
	// Individual functions are called when menu items are selected
	m1_gui_let_update_fw();
}

/*============================================================================*/
/**
  * @brief Manage saved WiFi networks
  * @param None
  * @retval None
  */
/*============================================================================*/
void wifi_saved_networks(void)
{
	S_M1_Buttons_Status this_button_status;
	S_M1_Main_Q_t q_item;
	BaseType_t ret;

	m1_gui_let_update_fw();

	// Show saved networks (placeholder - would load from storage)
	m1_u8g2_firstpage();
	u8g2_SetFont(&m1_u8g2, M1_DISP_MAIN_MENU_FONT_N);
	u8g2_DrawStr(&m1_u8g2, 6, 15, "Saved Networks");
	u8g2_DrawStr(&m1_u8g2, 6, 30, "Feature coming soon...");
	u8g2_DrawStr(&m1_u8g2, 6, 45, "Will store WiFi");
	u8g2_DrawStr(&m1_u8g2, 6, 58, "credentials for reuse");
	u8g2_DrawStr(&m1_u8g2, 6, 64, "Press BACK to return");
	m1_u8g2_nextpage();

	while (1) {
		ret = xQueueReceive(main_q_hdl, &q_item, portMAX_DELAY);
		if (ret == pdTRUE && q_item.q_evt_type == Q_EVENT_KEYPAD) {
			ret = xQueueReceive(button_events_q_hdl, &this_button_status, 0);
			if (this_button_status.event[BUTTON_BACK_KP_ID] == BUTTON_EVENT_CLICK) {
				xQueueReset(main_q_hdl);
				break;
			}
		}
	}
}

/*============================================================================*/
/**
  * @brief Connect to WiFi network - scan and connect interface  
  * @param None
  * @retval None
  */
/*============================================================================*/
void wifi_connect_network(void)
{
	S_M1_Buttons_Status this_button_status;
	S_M1_Main_Q_t q_item;
	BaseType_t ret;
	ctrl_cmd_t app_req = CTRL_CMD_DEFAULT_REQ();
	uint16_t current_ap_selection = 0;
	uint16_t list_count = 0;

	m1_gui_let_update_fw();

	// Show scanning message
	m1_u8g2_firstpage();
	u8g2_SetFont(&m1_u8g2, M1_DISP_MAIN_MENU_FONT_N);
	u8g2_DrawStr(&m1_u8g2, 6, 15, "Connect to Network");
	u8g2_DrawStr(&m1_u8g2, 6, 30, "Scanning networks...");
	u8g2_DrawXBMP(&m1_u8g2, M1_LCD_DISPLAY_WIDTH/2 - 18/2, M1_LCD_DISPLAY_HEIGHT/2 - 2, 18, 32, hourglass_18x32);
	m1_u8g2_nextpage();

	// Perform WiFi scan
	app_req.cmd = CTRL_CMD_GET_WIFI_SCAN_LIST;
	ret = wlan_ctrl_request(&app_req, &app_req);
	if (ret != SUCCESS) {
		// Show error message
		m1_u8g2_firstpage();
		u8g2_SetFont(&m1_u8g2, M1_DISP_MAIN_MENU_FONT_N);
		u8g2_DrawStr(&m1_u8g2, 6, 15, "WiFi Scan Failed");
		u8g2_DrawStr(&m1_u8g2, 6, 30, "Check ESP32 module");
		u8g2_DrawStr(&m1_u8g2, 6, 60, "Press BACK to exit");
		m1_u8g2_nextpage();
		
		while (1) {
			ret = xQueueReceive(main_q_hdl, &q_item, portMAX_DELAY);
			if (ret == pdTRUE && q_item.q_evt_type == Q_EVENT_KEYPAD) {
				ret = xQueueReceive(button_events_q_hdl, &this_button_status, 0);
				if (this_button_status.event[BUTTON_BACK_KP_ID] == BUTTON_EVENT_CLICK) {
					xQueueReset(main_q_hdl);
					return;
				}
			}
		}
	}

	list_count = wifi_ap_list_print(&app_req, true, &current_ap_selection);

	while (1) {
		ret = xQueueReceive(main_q_hdl, &q_item, portMAX_DELAY);
		if (ret == pdTRUE) {
			if (q_item.q_evt_type == Q_EVENT_KEYPAD) {
				ret = xQueueReceive(button_events_q_hdl, &this_button_status, 0);
				if (this_button_status.event[BUTTON_BACK_KP_ID] == BUTTON_EVENT_CLICK) {
					// Free allocated memory before exit
					if (app_req.u.wifi_ap_scan.out_list != NULL) {
						free(app_req.u.wifi_ap_scan.out_list);
					}
					xQueueReset(main_q_hdl);
					break;
				}
				else if (this_button_status.event[BUTTON_UP_KP_ID] == BUTTON_EVENT_CLICK) {
					if (list_count)
						wifi_ap_list_print(&app_req, true, &current_ap_selection);
				}
				else if (this_button_status.event[BUTTON_DOWN_KP_ID] == BUTTON_EVENT_CLICK) {
					if (list_count)
						wifi_ap_list_print(&app_req, false, &current_ap_selection);
				}
				else if (this_button_status.event[BUTTON_OK_KP_ID] == BUTTON_EVENT_CLICK) {
					if (list_count) {
						wifi_connect_to_selected_ap(&app_req);
						// Connection handled, display will be redrawn when user returns
					}
				}
			}
		}
	}
}

/*============================================================================*/
/**
  * @brief Search for WiFi networks by SSID name
  * @param None  
  * @retval None
  */
/*============================================================================*/
void wifi_scan_by_ssid(void)
{
	S_M1_Buttons_Status this_button_status;
	S_M1_Main_Q_t q_item;
	BaseType_t ret;

	m1_gui_let_update_fw();

	// Show SSID search interface (placeholder)
	m1_u8g2_firstpage();
	u8g2_SetFont(&m1_u8g2, M1_DISP_MAIN_MENU_FONT_N);
	u8g2_DrawStr(&m1_u8g2, 6, 15, "Scan by SSID");
	u8g2_DrawStr(&m1_u8g2, 6, 30, "Feature coming soon...");
	u8g2_DrawStr(&m1_u8g2, 6, 45, "Will allow searching");
	u8g2_DrawStr(&m1_u8g2, 6, 58, "for specific networks");
	u8g2_DrawStr(&m1_u8g2, 6, 64, "Press BACK to return");
	m1_u8g2_nextpage();

	while (1) {
		ret = xQueueReceive(main_q_hdl, &q_item, portMAX_DELAY);
		if (ret == pdTRUE && q_item.q_evt_type == Q_EVENT_KEYPAD) {
			ret = xQueueReceive(button_events_q_hdl, &this_button_status, 0);
			if (this_button_status.event[BUTTON_BACK_KP_ID] == BUTTON_EVENT_CLICK) {
				xQueueReset(main_q_hdl);
				break;
			}
		}
	}
}

/*============================================================================*/
/**
  * @brief Configure and manage WiFi file server
  * @param None
  * @retval None  
  */
/*============================================================================*/
void wifi_file_server_config(void)
{
	S_M1_Buttons_Status this_button_status;
	S_M1_Main_Q_t q_item;
	BaseType_t ret;

	m1_gui_let_update_fw();

	// Show file server config (placeholder)
	m1_u8g2_firstpage();
	u8g2_SetFont(&m1_u8g2, M1_DISP_MAIN_MENU_FONT_N);
	u8g2_DrawStr(&m1_u8g2, 6, 15, "WiFi File Server");
	u8g2_DrawStr(&m1_u8g2, 6, 30, "Feature coming soon...");
	u8g2_DrawStr(&m1_u8g2, 6, 45, "Will enable wireless");
	u8g2_DrawStr(&m1_u8g2, 6, 58, "file transfers");
	u8g2_DrawStr(&m1_u8g2, 6, 64, "Press BACK to return");
	m1_u8g2_nextpage();

	while (1) {
		ret = xQueueReceive(main_q_hdl, &q_item, portMAX_DELAY);
		if (ret == pdTRUE && q_item.q_evt_type == Q_EVENT_KEYPAD) {
			ret = xQueueReceive(button_events_q_hdl, &this_button_status, 0);
			if (this_button_status.event[BUTTON_BACK_KP_ID] == BUTTON_EVENT_CLICK) {
				xQueueReset(main_q_hdl);
				break;
			}
		}
	}
}



/*============================================================================*/
/**
  * @brief Connect to selected WiFi AP with password input
  * @param app_req WiFi scan request with AP list
  * @retval None
  */
/*============================================================================*/
void wifi_connect_to_selected_ap(ctrl_cmd_t *app_req)
{
	S_M1_Buttons_Status this_button_status;
	S_M1_Main_Q_t q_item;
	BaseType_t ret;
	ctrl_cmd_t connect_req = CTRL_CMD_DEFAULT_REQ();
	wifi_ap_scan_list_t *w_scan_p;
	wifi_scanlist_t *selected_ap;
	char password[PASSWORD_LENGTH] = {0};
	uint8_t result;

	if (!app_req || !app_req->u.wifi_ap_scan.out_list) {
		return;
	}

	w_scan_p = &app_req->u.wifi_ap_scan;
	selected_ap = &w_scan_p->out_list[current_ap_selection];

	// Check if network needs password (not open)
	if (selected_ap->encryption_mode != WIFI_AUTH_OPEN) {
		// Get password input from user
		result = wifi_input_password(password, sizeof(password) - 1);
		if (!result) {
			return; // User cancelled
		}
	}

	// Show connecting status
	m1_u8g2_firstpage();
	u8g2_SetFont(&m1_u8g2, M1_DISP_MAIN_MENU_FONT_N);
	u8g2_DrawStr(&m1_u8g2, 6, 15, "Connecting...");
	u8g2_DrawStr(&m1_u8g2, 6, 30, (char*)selected_ap->ssid);
	u8g2_DrawXBMP(&m1_u8g2, M1_LCD_DISPLAY_WIDTH/2 - 18/2, M1_LCD_DISPLAY_HEIGHT/2 - 2, 18, 32, hourglass_18x32);
	m1_u8g2_nextpage();

	// Setup connection request
	strncpy((char*)connect_req.u.wifi_ap_config.ssid, (char*)selected_ap->ssid, SSID_LENGTH - 1);
	strncpy((char*)connect_req.u.wifi_ap_config.pwd, password, PASSWORD_LENGTH - 1);
	connect_req.u.wifi_ap_config.encryption_mode = selected_ap->encryption_mode;
	connect_req.u.wifi_ap_config.channel = selected_ap->channel;

	// Attempt connection
	result = wifi_connect_ap(&connect_req);

	// Show result
	m1_u8g2_firstpage();
	u8g2_SetFont(&m1_u8g2, M1_DISP_MAIN_MENU_FONT_N);
	if (result == SUCCESS) {
		u8g2_DrawStr(&m1_u8g2, 6, 15, "Connected!");
		u8g2_DrawStr(&m1_u8g2, 6, 30, (char*)selected_ap->ssid);
		// u8g2_DrawXBMP(&m1_u8g2, M1_LCD_DISPLAY_WIDTH/2 - 16/2, M1_LCD_DISPLAY_HEIGHT/2 + 5, 16, 16, wifi_ok_16x16);
		u8g2_DrawStr(&m1_u8g2, 80, 45, "OK!");
		
		// Start file server for wireless transfers
		wifi_start_file_server();
	} else {
		u8g2_DrawStr(&m1_u8g2, 6, 15, "Failed to connect");
		u8g2_DrawStr(&m1_u8g2, 6, 30, "Check password");
		// u8g2_DrawXBMP(&m1_u8g2, M1_LCD_DISPLAY_WIDTH/2 - 16/2, M1_LCD_DISPLAY_HEIGHT/2 + 5, 16, 16, wifi_error_32x32);
		u8g2_DrawStr(&m1_u8g2, 80, 45, "ERR");
	}
	u8g2_DrawStr(&m1_u8g2, 6, 60, "Press BACK to continue");
	m1_u8g2_nextpage();

	// Wait for user input
	while (1) {
		ret = xQueueReceive(main_q_hdl, &q_item, portMAX_DELAY);
		if (ret == pdTRUE && q_item.q_evt_type == Q_EVENT_KEYPAD) {
			ret = xQueueReceive(button_events_q_hdl, &this_button_status, 0);
			if (this_button_status.event[BUTTON_BACK_KP_ID] == BUTTON_EVENT_CLICK) {
				break;
			}
		}
	}
} // void wifi_connect_to_selected_ap(ctrl_cmd_t *app_req)



/*============================================================================*/
/**
  * @brief Simple password input using button navigation
  * @param password Buffer to store password
  * @param max_len Maximum password length
  * @retval 1 if password entered, 0 if cancelled
  */
/*============================================================================*/
uint8_t wifi_input_password(char *password, uint8_t max_len)
{
	S_M1_Buttons_Status this_button_status;
	S_M1_Main_Q_t q_item;
	BaseType_t ret;
	uint8_t char_idx = 0;
	uint8_t pwd_len = 0;
	uint8_t needs_redraw = 1;
	char display_pwd[PASSWORD_LENGTH];
	
	// Character set for password input (simplified)
	const char charset[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!@#$%^&*()";
	const uint8_t charset_len = strlen(charset);

	memset(password, 0, max_len + 1);
	char_idx = 0; // Start with '0'

	while (1) {
		if (needs_redraw) {
			needs_redraw = 0;
			
			// Create display password (show asterisks)
			memset(display_pwd, 0, sizeof(display_pwd));
			for (uint8_t i = 0; i < pwd_len; i++) {
				display_pwd[i] = '*';
			}
			
			m1_u8g2_firstpage();
			u8g2_SetFont(&m1_u8g2, M1_DISP_MAIN_MENU_FONT_N);
			u8g2_DrawStr(&m1_u8g2, 6, 12, "Enter WiFi Password:");
			
			// Show current password
			u8g2_DrawStr(&m1_u8g2, 6, 28, display_pwd);
			
			// Show current character selection
			char current_char[2] = {charset[char_idx], '\0'};
			u8g2_DrawStr(&m1_u8g2, 6 + pwd_len * 8, 44, "^");
			u8g2_DrawStr(&m1_u8g2, 6 + pwd_len * 8, 36, current_char);
			
			// Instructions
			u8g2_SetFont(&m1_u8g2, M1_DISP_SUB_MENU_FONT_N);
			u8g2_DrawStr(&m1_u8g2, 2, 58, "UP/DN=char OK=add L/R=nav");
			m1_u8g2_nextpage();
		}

		ret = xQueueReceive(main_q_hdl, &q_item, portMAX_DELAY);
		if (ret != pdTRUE || q_item.q_evt_type != Q_EVENT_KEYPAD) continue;

		ret = xQueueReceive(button_events_q_hdl, &this_button_status, 0);
		if (ret != pdTRUE) continue;

		if (this_button_status.event[BUTTON_BACK_KP_ID] == BUTTON_EVENT_CLICK) {
			return 0; // Cancelled
		}
		
		if (this_button_status.event[BUTTON_UP_KP_ID] == BUTTON_EVENT_CLICK) {
			char_idx = (char_idx + 1) % charset_len;
			needs_redraw = 1;
		}
		
		if (this_button_status.event[BUTTON_DOWN_KP_ID] == BUTTON_EVENT_CLICK) {
			char_idx = (char_idx == 0) ? (charset_len - 1) : (char_idx - 1);
			needs_redraw = 1;
		}
		
		if (this_button_status.event[BUTTON_OK_KP_ID] == BUTTON_EVENT_CLICK) {
			if (pwd_len < max_len) {
				password[pwd_len] = charset[char_idx];
				pwd_len++;
				needs_redraw = 1;
			}
		}
		
		if (this_button_status.event[BUTTON_LEFT_KP_ID] == BUTTON_EVENT_CLICK) {
			if (pwd_len > 0) {
				pwd_len--;
				password[pwd_len] = '\0';
				needs_redraw = 1;
			}
		}
		
		if (this_button_status.event[BUTTON_RIGHT_KP_ID] == BUTTON_EVENT_CLICK) {
			if (pwd_len > 0) {
				password[pwd_len] = '\0';
				return 1; // Password entered
			}
		}
	}
} // uint8_t wifi_input_password(char *password, uint8_t max_len)


/*============================================================================*/
/**
  * @brief Show detailed information about selected Access Point  
  * @param app_req WiFi scan request with AP list
  * @param selection Index of selected AP
  * @retval None
  */
/*============================================================================*/
void wifi_show_ap_details(ctrl_cmd_t *app_req, uint16_t selection)
{
	S_M1_Buttons_Status this_button_status;
	S_M1_Main_Q_t q_item;
	BaseType_t ret;
	wifi_ap_scan_list_t *w_scan_p;
	wifi_scanlist_t *selected_ap;
	char security_str[16];
	char signal_str[16];

	if (!app_req || !app_req->u.wifi_ap_scan.out_list) {
		return;
	}

	w_scan_p = &app_req->u.wifi_ap_scan;
	selected_ap = &w_scan_p->out_list[selection];

	// Convert encryption mode to string
	switch (selected_ap->encryption_mode) {
		case WIFI_AUTH_OPEN: strcpy(security_str, "Open"); break;
		case WIFI_AUTH_WEP: strcpy(security_str, "WEP"); break;
		case WIFI_AUTH_WPA_PSK: strcpy(security_str, "WPA"); break;
		case WIFI_AUTH_WPA2_PSK: strcpy(security_str, "WPA2"); break;
		case WIFI_AUTH_WPA_WPA2_PSK: strcpy(security_str, "WPA/WPA2"); break;
		case WIFI_AUTH_WPA2_ENTERPRISE: strcpy(security_str, "Enterprise"); break;
		default: strcpy(security_str, "Unknown"); break;
	}

	// Convert signal strength to string
	snprintf(signal_str, sizeof(signal_str), "%d dBm", selected_ap->rssi);

	// Display AP details
	m1_u8g2_firstpage();
	u8g2_SetFont(&m1_u8g2, M1_DISP_MAIN_MENU_FONT_S);
	
	// SSID (truncated if too long)
	char ssid_display[17];
	strncpy(ssid_display, (char*)selected_ap->ssid, 16);
	ssid_display[16] = '\0';
	u8g2_DrawStr(&m1_u8g2, 2, 10, "SSID:");
	u8g2_DrawStr(&m1_u8g2, 30, 10, ssid_display);
	
	// Channel
	char ch_str[8];
	snprintf(ch_str, sizeof(ch_str), "Ch %d", selected_ap->channel);
	u8g2_DrawStr(&m1_u8g2, 2, 20, "Channel:");
	u8g2_DrawStr(&m1_u8g2, 50, 20, ch_str);
	
	// Security
	u8g2_DrawStr(&m1_u8g2, 2, 30, "Security:");
	u8g2_DrawStr(&m1_u8g2, 50, 30, security_str);
	
	// Signal strength  
	u8g2_DrawStr(&m1_u8g2, 2, 40, "Signal:");
	u8g2_DrawStr(&m1_u8g2, 40, 40, signal_str);
	
	// BSSID (MAC address) - first line
	char bssid_str1[13], bssid_str2[13];
	snprintf(bssid_str1, sizeof(bssid_str1), "%.2X:%.2X:%.2X:%.2X", 
		selected_ap->bssid[0], selected_ap->bssid[1],
		selected_ap->bssid[2], selected_ap->bssid[3]);
	snprintf(bssid_str2, sizeof(bssid_str2), "%.2X:%.2X", 
		selected_ap->bssid[4], selected_ap->bssid[5]);
	u8g2_DrawStr(&m1_u8g2, 2, 50, "MAC:");
	u8g2_DrawStr(&m1_u8g2, 25, 50, bssid_str1);
	u8g2_DrawStr(&m1_u8g2, 25, 60, bssid_str2);
	
	u8g2_DrawStr(&m1_u8g2, 2, 64, "Press BACK to return");
	m1_u8g2_nextpage();

	// Wait for user input
	while (1) {
		ret = xQueueReceive(main_q_hdl, &q_item, portMAX_DELAY);
		if (ret == pdTRUE && q_item.q_evt_type == Q_EVENT_KEYPAD) {
			ret = xQueueReceive(button_events_q_hdl, &this_button_status, 0);
			if (this_button_status.event[BUTTON_BACK_KP_ID] == BUTTON_EVENT_CLICK) {
				break;
			}
		}
	}
} // void wifi_show_ap_details(ctrl_cmd_t *app_req, uint16_t selection)



/*============================================================================*/
/**
  * @brief Start HTTP file server for wireless file transfers
  * @param None
  * @retval None
  */
/*============================================================================*/
void wifi_start_file_server(void)
{
	// TODO: Implement HTTP file server
	// This would create a web interface accessible at the M1's IP address
	// allowing users to:
	// - Upload firmware files wirelessly
	// - Browse/download files from SD card  
	// - Manage device settings via web UI
	// 
	// Implementation would require:
	// - HTTP server on ESP32-C6
	// - File upload/download handlers
	// - Web interface (HTML/CSS/JS)
	// - Integration with SD card file system
	
	M1_LOG_I("WiFi", "File server functionality - coming soon!");
}
