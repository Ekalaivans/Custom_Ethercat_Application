#ifndef APP_ETHERCAT_MANAGER_H
#define APP_ETHERCAT_MANAGER_H

#include <iostream>
#include <cstdint>
#include <atomic>
#include "define.h"
#include "espec_ethercat.h"

struct Ethercat_Data_t {
    uint16_t encoder_counter; // EL5101 (Pos 1)
    int32_t  lvdt_position;   // EL5072 (Pos 2)
    uint8_t  digital_outputs; // EL2008 (Pos 3)
    int16_t  analog_input_ch1;// EL3008 (Pos 4)
    int32_t  strain_bridge;   // EL3356 (Pos 5)
    uint32_t slaves_responding;
    bool     link_active;
};

class EthercatManager {
public:
    EthercatManager();
    ~EthercatManager();

    bool init();
    void activate();
    void process_cycle(bool do_ch1);
    void release();

    Ethercat_Data_t get_data() const { return m_data; }
    bool is_running() const { return m_running; }

private:
    Espec_Master_t m_master;
    Espec_Domain_t m_domain;

    // Slave Handles
    Espec_Slave_t m_slave_ek1100;
    Espec_Slave_t m_slave_el5101;
    Espec_Slave_t m_slave_el5072;
    Espec_Slave_t m_slave_el2008;
    Espec_Slave_t m_slave_el3008;
    Espec_Slave_t m_slave_el3356;

    // PDO Handles
    Espec_PDO_t m_pdo_encoder; // EL5101 (0x6000:02)
    Espec_PDO_t m_pdo_lvdt;    // EL5072 (0x6001:01)
    Espec_PDO_t m_pdo_dig_out; // EL2008 (0x7000:01)
    Espec_PDO_t m_pdo_ana_in;  // EL3008 (0x6000:11)
    Espec_PDO_t m_pdo_strain;  // EL3356 (0x6000:11)

    Ethercat_Data_t m_data;
    std::atomic<bool> m_running;
};

#endif // APP_ETHERCAT_MANAGER_H
