# Config library CMakeLists.txt

add_library(tsunb_config
    board_config.cpp
    payload_config.cpp
)

target_include_directories(tsunb_config PUBLIC
    .
    ..
)

target_link_libraries(tsunb_config
    utils_lib
    pico_stdlib
    hardware_gpio
)
