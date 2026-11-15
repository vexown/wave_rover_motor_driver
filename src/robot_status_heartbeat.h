/******************************************************************************
 * @file robot_status_heartbeat.h
 * @brief Sends this board's heartbeat to the wave_rover_driver board.
 *
 * The wave_rover_driver board shows one row per controller of the robot on
 * its web page (STATUS panel). This firmware reports itself there by sending
 * a robot_status_msg_t (robot_status_msg.h) over ESP-NOW once per second.
 ******************************************************************************/
#ifndef ROBOT_STATUS_HEARTBEAT_H
#define ROBOT_STATUS_HEARTBEAT_H

#include "esp_err.h"

/**
 * @brief Start the heartbeat task.
 *
 * Call after esp_now_comm_init() and after the wave_rover_driver board has been
 * added as an ESP-NOW peer.
 *
 * @param fw_version This firmware's version, e.g. "1.0.7". Longer than 11 characters is cut.
 * @return ESP_OK on success,
 *         ESP_ERR_INVALID_ARG if fw_version is NULL,
 *         ESP_ERR_NO_MEM if the task could not be created.
 */
esp_err_t robot_status_heartbeat_start(const char *fw_version);

#endif /* ROBOT_STATUS_HEARTBEAT_H */
