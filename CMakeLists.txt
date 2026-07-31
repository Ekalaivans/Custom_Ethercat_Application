cmake_minimum_required(VERSION 3.10)
project(Espec_Test C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    /usr/local/include
    /home/erl/Custom_EtherCAT
    /opt/etherlab/include
)

# Link directories
link_directories(
    /usr/local/lib
    /home/erl/Custom_EtherCAT
    /opt/etherlab/lib
)

# Source files
set(SOURCES
    code/EthercatManager.cpp
    code/main.cpp
)

# Executable target
add_executable(espec_Test ${SOURCES})

# Target link libraries (Espec library and IgH EtherCAT master)
target_link_libraries(espec_Test
    espec_ethercat
    ethercat
    pthread
)

message(STATUS "[CMAKE] Configured Espec_Firmware_App successfully!")
