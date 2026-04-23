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


#ifndef M1_WIFI_H_
#define M1_WIFI_H_

// Forward declaration
struct Ctrl_cmd_t;
typedef struct Ctrl_cmd_t ctrl_cmd_t;

void menu_wifi_init(void);
void menu_wifi_exit(void);

void menu_wifi_init(void);
void wifi_scan_ap(void);
void wifi_config(void);
void wifi_connect_to_selected_ap(ctrl_cmd_t *app_req);
uint8_t wifi_input_password(char *password, uint8_t max_len);
void wifi_start_file_server(void);

#endif /* M1_WIFI_H_ */
