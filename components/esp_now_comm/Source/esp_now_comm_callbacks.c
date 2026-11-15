#include "esp_now_comm_callbacks.h"
#include "esp_log.h"
#include <string.h>

extern void motor_control_handle_command(const uint8_t *data, size_t len); // from motor_control component
extern const uint8_t wave_rover_driver_mac[6]; // from main.c

#define TAG "ESP_NOW_COMM_CALLBACK"

void on_data_send_callback(const uint8_t *mac_addr, esp_now_send_status_t status)
{
    /* Called after every send attempt, successful or not. For a unicast send (the only kind
     * this firmware makes), ESP_NOW_SEND_SUCCESS means the peer's WiFi MAC layer confirmed
     * receiving the frame. It says nothing about the peer's application handling it.
     * A broadcast has no single receiver to confirm it, so its status would not mean this.
     *
     * The only thing this firmware sends is the heartbeat, once per second. Log only when
     * the result changes, so the log shows the peer going away and coming back, not every send. */
    static bool is_first_result = true;
    static esp_now_send_status_t last_status = ESP_NOW_SEND_SUCCESS;

    if (is_first_result || status != last_status)
    {
        ESP_LOGI(TAG, "Send to %02x:%02x:%02x:%02x:%02x:%02x: %s",
                 mac_addr[0], mac_addr[1], mac_addr[2],
                 mac_addr[3], mac_addr[4], mac_addr[5],
                 (status == ESP_NOW_SEND_SUCCESS) ? "received at the peer's WiFi MAC layer"
                                                  : "NOT received at the peer's WiFi MAC layer (peer off, out of range or on another channel)");
        is_first_result = false;
        last_status = status;
    }
}

void on_data_recv_callback(const uint8_t *mac_addr, const uint8_t *data, int len)
{
    /* Log the reception event with peer MAC address and data length */
    ESP_LOGI(TAG, "Received %d bytes from %02x:%02x:%02x:%02x:%02x:%02x", 
             len, mac_addr[0], mac_addr[1], mac_addr[2], 
             mac_addr[3], mac_addr[4], mac_addr[5]);
    
    /* Print the received message as an ASCII string */
    ESP_LOGI(TAG, "Data: %.*s", len, (char*)data);

    /* Check if the message came from the wave_rover_driver controller */
    if (memcmp(mac_addr, wave_rover_driver_mac, 6) == 0) 
    {
        /* Handle motor control command from authorized peer */
        ESP_LOGI(TAG, "Motor command from authorized peer, forwarding to motor control");
        motor_control_handle_command(data, len);
    }
    else
    {
        /* Log message from unauthorized/unknown peer */
        ESP_LOGW(TAG, "Received data from unknown peer - ignoring");
    }
}
