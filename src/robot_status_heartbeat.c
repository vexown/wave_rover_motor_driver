/******************************************************************************
 * @file robot_status_heartbeat.c
 * @brief Sends this board's heartbeat to the wave_rover_driver board.
 ******************************************************************************/

/*******************************************************************************/
/*                                 INCLUDES                                    */
/*******************************************************************************/
#include "robot_status_heartbeat.h"
#include "robot_status_msg.h"
#include "esp_now_comm.h"
#include "motor_control.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>

/*******************************************************************************/
/*                                  MACROS                                     */
/*******************************************************************************/
#define TAG "HEARTBEAT"

#define HEARTBEAT_TASK_STACK_SIZE   3072
#define HEARTBEAT_TASK_PRIORITY     (tskIDLE_PRIORITY + 2)

/*******************************************************************************/
/*                     GLOBAL VARIABLES DECLARATIONS                           */
/*******************************************************************************/
extern const uint8_t wave_rover_driver_mac[6]; /* from main.c, where it is also added as an ESP-NOW peer */

/*******************************************************************************/
/*                             STATIC VARIABLES                                */
/*******************************************************************************/
static char heartbeat_fw_version[ROBOT_STATUS_FW_VERSION_LEN];

/*******************************************************************************/
/*                     STATIC FUNCTION DECLARATIONS                            */
/*******************************************************************************/
static void heartbeat_task(void *pvParameters);

/*******************************************************************************/
/*                     GLOBAL FUNCTION DEFINITIONS                             */
/*******************************************************************************/

esp_err_t robot_status_heartbeat_start(const char *fw_version)
{
    if (fw_version == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    /* snprintf always zero-terminates. A version that does not fit is cut, which is fine for display. */
    (void)snprintf(heartbeat_fw_version, sizeof(heartbeat_fw_version), "%s", fw_version);

    if (xTaskCreate(heartbeat_task, "heartbeat", HEARTBEAT_TASK_STACK_SIZE, NULL, HEARTBEAT_TASK_PRIORITY, NULL) != pdPASS)
    {
        ESP_LOGE(TAG, "Failed to create the heartbeat task");
        return ESP_ERR_NO_MEM;
    }

    ESP_LOGI(TAG, "Heartbeat to the wave_rover_driver board started (every %d ms)", ROBOT_STATUS_PERIOD_MS);
    return ESP_OK;
}

/*******************************************************************************/
/*                     STATIC FUNCTION DEFINITIONS                             */
/*******************************************************************************/

static void heartbeat_task(void *pvParameters)
{
    (void)pvParameters;

    esp_err_t last_send_ret = ESP_OK;
    TickType_t last_wake_time = xTaskGetTickCount();

    while (1)
    {
        uint16_t flags = 0;
        if (motor_control_is_moving()) flags |= ROBOT_MOTOR_FLAG_MOVING;

        robot_status_msg_t heartbeat =
        {
            .magic         = { ROBOT_STATUS_MAGIC_0, ROBOT_STATUS_MAGIC_1 },
            .proto_version = ROBOT_STATUS_PROTO_VERSION,
            .node_id       = ROBOT_NODE_MOTOR,
            .uptime_s      = (uint32_t)(esp_timer_get_time() / 1000000),
            .flags         = flags,
            .last_error    = 0,     /* No error codes defined for the motor controller yet */
        };
        (void)snprintf(heartbeat.fw_version, sizeof(heartbeat.fw_version), "%s", heartbeat_fw_version); /* Same size as the source, cannot be cut */

        /* ESP_OK here only means the packet was queued. Whether the driver's WiFi MAC layer
         * received it is reported in on_data_send_callback(). Log only when the result changes. */
        esp_err_t send_ret = esp_now_comm_send(wave_rover_driver_mac, (const uint8_t *)&heartbeat, sizeof(heartbeat));
        if (send_ret != last_send_ret)
        {
            if (send_ret != ESP_OK)
            {
                ESP_LOGW(TAG, "Heartbeat could not be sent: %s", esp_err_to_name(send_ret));
            }
            else
            {
                ESP_LOGI(TAG, "Heartbeat is being sent again");
            }
            last_send_ret = send_ret;
        }

        vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(ROBOT_STATUS_PERIOD_MS));
    }
}
