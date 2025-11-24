
idf_component_register(SRCS "main.cpp" "temperatureLogger.cpp" "dataLogging.cpp" "system/sntpClient.cpp" "system/webServer.cpp" "system/websocket.cpp" "system/systemStatus.cpp" "system/wifiManager.cpp"
                    INCLUDE_DIRS ".")

# littlefs_create_partition_image(frontend ../frontend/dist FLASH_IN_PROJECT)
littlefs_create_partition_image(frontend ../frontend/dist)

# idf_build_set_property(COMPILE_OPTIONS "-DARDUINO" APPEND)
# idf_build_set_property(COMPILE_OPTIONS "-I${CMAKE_CURRENT_SOURCE_DIR}/../managed_components/espressif__arduino-esp32/cores/esp32/" APPEND)
