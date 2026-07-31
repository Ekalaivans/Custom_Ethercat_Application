#include "EthercatManager.h"
#include <iostream>
#include <iomanip>

EthercatManager::EthercatManager() 
    : m_master(nullptr), m_domain(nullptr),
      m_slave_ek1100(nullptr), m_slave_el5101(nullptr), m_slave_el5072(nullptr),
      m_slave_el2008(nullptr), m_slave_el3008(nullptr), m_slave_el3356(nullptr),
      m_pdo_encoder(nullptr), m_pdo_lvdt(nullptr), m_pdo_dig_out(nullptr),
      m_pdo_ana_in(nullptr), m_pdo_strain(nullptr), m_running(false) {
    m_data = {};
}

EthercatManager::~EthercatManager() {
    release();
}

bool EthercatManager::init() {
    std::cout << "[Firmware] Initializing ERL Spectra EtherCAT Manager...\n";

    // 1. Request Master 0
    m_master = Espec_request_master(0);
    if (!m_master) {
        std::cerr << "[Firmware_Error] Failed to request Master 0.\n";
        return false;
    }

    // 2. Create Domain
    m_domain = Espec_create_domain(m_master);
    if (!m_domain) {
        std::cerr << "[Firmware_Error] Failed to create Domain.\n";
        release();
        return false;
    }

    // 3. Configure all 6 Slaves on the EtherCAT ring using macros from define.h
    std::cout << "[Firmware] Configuring 6 Beckhoff Slaves...\n";

    m_slave_ek1100 = Espec_slave_config(m_master, 0, 0, VENDOR_BECKHOFF, PRODUCT_EK1100);
    m_slave_el5101 = Espec_slave_config(m_master, 0, 1, VENDOR_BECKHOFF, PRODUCT_EL5101);
    m_slave_el5072 = Espec_slave_config(m_master, 0, 2, VENDOR_BECKHOFF, PRODUCT_EL5072);
    m_slave_el2008 = Espec_slave_config(m_master, 0, 3, VENDOR_BECKHOFF, PRODUCT_EL2008);
    m_slave_el3008 = Espec_slave_config(m_master, 0, 4, VENDOR_BECKHOFF, PRODUCT_EL3008);
    m_slave_el3356 = Espec_slave_config(m_master, 0, 5, VENDOR_BECKHOFF, PRODUCT_EL3356);

    if (!m_slave_ek1100 || !m_slave_el5101 || !m_slave_el5072 || 
        !m_slave_el2008 || !m_slave_el3008 || !m_slave_el3356) {
        std::cerr << "[Firmware_Error] One or more slave configurations failed.\n";
        release();
        return false;
    }

    // 4. Register PDO Entries using macros from define.h
    std::cout << "[Firmware] Registering PDO entries from define.h...\n";

    // Pos 1: EL5101 Encoder Counter (0x6000:02, 16-bit)
    m_pdo_encoder = Espec_slave_register_pdo(m_slave_el5101, PDO_EL5101_COUNTER_INDEX, PDO_EL5101_COUNTER_SUBINDEX, PDO_EL5101_COUNTER_BITS);

    // Pos 2: EL5072 LVDT Channel 1 Position Value (0x6001:01, 32-bit)
    m_pdo_lvdt = Espec_slave_register_pdo(m_slave_el5072, PDO_EL5072_LVDT_INDEX, PDO_EL5072_LVDT_SUBINDEX, PDO_EL5072_LVDT_BITS);

    // Pos 3: EL2008 Channel 1 Digital Output (0x7000:01, 1-bit)
    m_pdo_dig_out = Espec_slave_register_pdo(m_slave_el2008, PDO_EL2008_DO1_INDEX, PDO_EL2008_DO1_SUBINDEX, PDO_EL2008_DO1_BITS);

    // Pos 4: EL3008 Analog Input Channel 1 Value (0x6000:11, 16-bit)
    m_pdo_ana_in = Espec_slave_register_pdo(m_slave_el3008, PDO_EL3008_AI1_INDEX, PDO_EL3008_AI1_SUBINDEX, PDO_EL3008_AI1_BITS);

    // Pos 5: EL3356 Resistor/Strain Bridge Value (0x6000:11, 32-bit)
    m_pdo_strain = Espec_slave_register_pdo(m_slave_el3356, PDO_EL3356_STRAIN_INDEX, PDO_EL3356_STRAIN_SUBINDEX, PDO_EL3356_STRAIN_BITS);

    if (!m_pdo_encoder || !m_pdo_lvdt || !m_pdo_dig_out || !m_pdo_ana_in || !m_pdo_strain) {
        std::cerr << "[Firmware_Error] PDO registration failed for one or more slaves.\n";
        release();
        return false;
    }

    std::cout << "[Firmware] All 6 Slaves & PDOs configured successfully!\n";
    return true;
}

void EthercatManager::activate() {
    if (!m_master) return;

    std::cout << "[Firmware] Activating EtherCAT Master...\n";
    if (Espec_master_activate(m_master) < 0) {
        std::cerr << "[Firmware_Error] Master activation failed.\n";
        release();
        return;
    }

    m_running = true;
    std::cout << "[Firmware] Master Activated! Domain Size: " << Espec_domain_size(m_domain) << " bytes.\n";
}

void EthercatManager::process_cycle(bool do_ch1) {
    if (!m_master || !m_running) return;

    // 1. Receive Process Data
    Espec_master_receive(m_master);

    // 2. Read Inputs from Slaves
    m_data.encoder_counter  = Espec_read_u16(m_pdo_encoder); // EL5101 16-bit
    m_data.lvdt_position    = Espec_read_s32(m_pdo_lvdt);    // EL5072 32-bit
    m_data.analog_input_ch1 = Espec_read_s16(m_pdo_ana_in);  // EL3008 16-bit
    m_data.strain_bridge    = Espec_read_s32(m_pdo_strain);  // EL3356 32-bit

    // 3. Write Digital Output Bit (EL2008 Pos 3 Ch1)
    m_data.digital_outputs = do_ch1 ? 0x01 : 0x00;
    Espec_write_bit(m_pdo_dig_out, do_ch1);

    // Query Master Bus Status
    Espec_Master_State_t m_state;
    Espec_master_get_state(m_master, &m_state);
    m_data.slaves_responding = m_state.slaves_responding;
    m_data.link_active        = m_state.link_up;

    // 4. Send Process Data
    Espec_master_send(m_master);
}

void EthercatManager::release() {
    m_running = false;
    if (m_master) {
        if (m_pdo_dig_out) {
            Espec_master_receive(m_master);
            Espec_write_bit(m_pdo_dig_out, false);
            Espec_master_send(m_master);
        }
        std::cout << "[Firmware] Releasing EtherCAT Master...\n";
        Espec_release_master(m_master);
        m_master = nullptr;
    }
}
