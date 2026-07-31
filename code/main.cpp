/****************=============================================================
 *
 * ERL Spectra EtherCAT Firmware Application Entry Point (main.cpp)
 * Company: ERL Spectra
 *
 *=============================================================================*/

#include <iostream>
#include <unistd.h>
#include <signal.h>
#include "EthercatManager.h"

static volatile bool g_running = true;

void signal_handler(int sig) {
    (void)sig;
    g_running = false;
}

int main() {
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    std::cout << "===========================================================\n";
    printf(" ERL Spectra EtherCAT Firmware Application\n");
    printf(" Library Version Magic: 0x%08X\n", Espec_version_magic());
    std::cout << "===========================================================\n\n";

    EthercatManager ecatManager;

    // Initialize EtherCAT Manager & configure all 6 slaves
    if (!ecatManager.init()) {
        std::cerr << "[Main_Error] EtherCAT initialization failed!\n";
        return -1;
    }

    // Activate Master
    ecatManager.activate();

    std::cout << "\nEntering 1ms Real-Time Cyclic Loop (Press Ctrl+C to Stop)...\n";
    std::cout << "-----------------------------------------------------------\n";

    uint32_t cycle_count = 0;
    bool output_state = false;

    while (g_running && ecatManager.is_running()) {
        // Toggle digital output Ch1 every TOGGLE_INTERVAL cycles (500ms)
        if (cycle_count % TOGGLE_INTERVAL == 0) {
            output_state = !output_state;
        }

        // Execute Real-Time Cyclic Process
        ecatManager.process_cycle(output_state);

        // Print telemetry every TELEMETRY_INTERVAL cycles (1000ms / 1 second)
        if (cycle_count % TELEMETRY_INTERVAL == 0) {
            Ethercat_Data_t data = ecatManager.get_data();
            printf("[Cycle %5u] Slaves: %u | Enc: %5u | LVDT: %8d | AI1: %6d | Strain: %8d | DO Ch1: %s\n",
                   cycle_count, data.slaves_responding, data.encoder_counter,
                   data.lvdt_position, data.analog_input_ch1, data.strain_bridge, data.digital_outputs ? "ON" : "OFF");
        }

        usleep(ECAT_CYCLE_TIME_US); // 1 ms cycle delay
        cycle_count++;
    }

    std::cout << "\n[Main] Shutdown signal received. Releasing EtherCAT resources...\n";
    ecatManager.release();
    std::cout << "[Main] Program finished successfully.\n";

    return 0;
}
