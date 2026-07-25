# ESP8266Audio (earlephilhower) — output-only subset for ESP-IDF.
# Only the I2S output classes are compiled; the bundled codecs/generators are
# intentionally omitted (not needed for direct ConsumeSample() playback and they
# add heavy, fragile builds on IDF v6). Add generator .cpp files here if needed.
idf_component_register(
    SRCS "src/AudioLogger.cpp"
         "src/AudioOutputI2S.cpp"
         "src/AudioOutputI2SNoDAC.cpp"
    INCLUDE_DIRS "src"
    REQUIRES espressif__arduino-esp32 esp_driver_i2s
)
