#include "console.h"

const console_cmd_t console_cmd[] = {
	{"info", con_cb_info},
	{"reset", con_cb_reset},
	{"restart", con_cb_reset},
	{"wifi_list", con_cb_wifi_list},
	{"wifi_connect", con_cb_wifi_conn},
	{"sock", con_cb_list_open_sockets},
	{"nvs", con_cb_list_nvs},
	{"nvs_erase", con_cb_erase_user_nvs},
	{"tasks", con_cb_tasks_info},
	{"partitions", con_cb_partitions_info},
	{"switch_partitions", con_cb_partitions_switch},
	{"approve", con_cb_fw_approve},
	//--------------------------------
};
const uint32_t console_cmd_sz = sizeof(console_cmd) / sizeof(console_cmd[0]);