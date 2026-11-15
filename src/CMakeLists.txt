# This file was automatically generated for projects
# without default 'CMakeLists.txt' file.

FILE(GLOB_RECURSE app_sources ${CMAKE_SOURCE_DIR}/src/*.*)

idf_component_register(SRCS ${app_sources}
                        REQUIRES esp_now_comm esp_wifi nvs_flash esp_timer wifi_manager motor_control ota_manager)
