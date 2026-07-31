/*****************************************************************************
 *
 * ERL Spectra EtherCAT Complete Library Interface (espec_ethercat.h)
 * Company: ERL Spectra
 * API Prefix: Espec_
 *
 * A comprehensive, production-grade C API wrapper around IgH EtherCAT Master
 * (ecrt.h) providing complete coverage of Master, Domain, Slave, DC Sync, 
 * Cyclic Process Data, CoE SDOs, SoE IDNs, and Emergency Handling.
 *
 ****************************************************************************/

#ifndef ESPEC_ETHERCAT_H
#define ESPEC_ETHERCAT_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/****************=============================================================
 * OPAQUE HANDLES & TYPES
 * ==========================================================================*/

typedef struct Espec_Master*   Espec_Master_t;
typedef struct Espec_Domain*   Espec_Domain_t;
typedef struct Espec_Slave*    Espec_Slave_t;
typedef struct Espec_PDO*      Espec_PDO_t;
typedef struct Espec_SDO_Req*  Espec_SDO_Req_t;

/* SDO Asynchronous Execution States */
typedef enum {
    ESPEC_SDO_IDLE = 0,
    ESPEC_SDO_BUSY,
    ESPEC_SDO_SUCCESS,
    ESPEC_SDO_ERROR
} Espec_SDO_State_t;

/* Slave Application Layer States */
typedef enum {
    ESPEC_SLAVE_STATE_UNKNOWN = 0,
    ESPEC_SLAVE_STATE_INIT    = 1,
    ESPEC_SLAVE_STATE_PREOP   = 2,
    ESPEC_SLAVE_STATE_BOOT    = 3,
    ESPEC_SLAVE_STATE_SAFEOP  = 4,
    ESPEC_SLAVE_STATE_OP      = 8
} Espec_Slave_State_t;

/* Bus Master State Structure */
typedef struct {
    uint32_t slaves_responding;
    bool     link_up;
    uint32_t al_states;
} Espec_Master_State_t;

/* Domain State Structure */
typedef struct {
    uint32_t working_counter;
    uint32_t wc_state; // 0 = Zero, 1 = Incomplete, 2 = Complete
    bool     redundancy_active;
} Espec_Domain_State_t;


/****************=============================================================
 * 1. MASTER LIFECYCLE & CORE APIS
 * ==========================================================================*/

/**
 * @brief Get the library version magic number.
 */
unsigned int Espec_version_magic(void);

/**
 * @brief Requests exclusive ownership of an EtherCAT Master instance.
 * @param master_index Index of the master (0 for primary master).
 * @return Espec_Master_t handle or NULL on failure.
 */
Espec_Master_t Espec_request_master(uint32_t master_index);

/**
 * @brief Releases the requested EtherCAT Master instance and frees all resources.
 * @param master Master handle.
 */
void Espec_release_master(Espec_Master_t master);

/**
 * @brief Resets master state machine and retries configuring slaves.
 * @param master Master handle.
 * @return 0 on success, negative error code on failure.
 */
int Espec_master_reset(Espec_Master_t master);


/****************=============================================================
 * 2. DOMAIN MANAGEMENT APIS
 * ==========================================================================*/

/**
 * @brief Creates a process data exchange domain.
 * @param master Master handle.
 * @return Espec_Domain_t handle or NULL on failure.
 */
Espec_Domain_t Espec_create_domain(Espec_Master_t master);

/**
 * @brief Get total size of domain process data in bytes.
 * @param domain Domain handle.
 * @return Domain size in bytes.
 */
size_t Espec_domain_size(Espec_Domain_t domain);

/**
 * @brief Get domain process data state (working counter status).
 * @param domain Domain handle.
 * @param state Output state structure pointer.
 */
void Espec_domain_state(Espec_Domain_t domain, Espec_Domain_State_t *state);


/****************=============================================================
 * 3. MASTER REAL-TIME & SYNCHRONIZATION APIS
 * ==========================================================================*/

/**
 * @brief Finalizes configuration phase and activates the master.
 * @param master Master handle.
 * @return 0 on success, negative error code on failure.
 */
int Espec_master_activate(Espec_Master_t master);

/**
 * @brief Deactivates master and returns to configuration mode.
 * @param master Master handle.
 */
void Espec_master_deactivate(Espec_Master_t master);

/**
 * @brief Receive Ethernet frames from NIC and process domain data. (Start of cycle)
 * @param master Master handle.
 */
void Espec_master_receive(Espec_Master_t master);

/**
 * @brief Queue process data and send Ethernet frames. (End of cycle)
 * @param master Master handle.
 */
void Espec_master_send(Espec_Master_t master);

/**
 * @brief Queries current master bus state.
 * @param master Master handle.
 * @param state Pointer to receive state.
 */
void Espec_master_get_state(Espec_Master_t master, Espec_Master_State_t *state);

/**
 * @brief Sets master application time (in nanoseconds) for Distributed Clocks (DC).
 * @param master Master handle.
 * @param time_ns Current Monotonic system time in nanoseconds.
 */
void Espec_master_application_time(Espec_Master_t master, uint64_t time_ns);

/**
 * @brief Queues synchronization datagram for reference clock.
 * @param master Master handle.
 */
void Espec_master_sync_reference_clock(Espec_Master_t master);

/**
 * @brief Queues synchronization datagrams for all slave clocks.
 * @param master Master handle.
 */
void Espec_master_sync_slave_clocks(Espec_Master_t master);


/****************=============================================================
 * 4. SLAVE & PDO CONFIGURATION APIS
 * ==========================================================================*/

/**
 * @brief Adds and configures a slave device on the ring.
 * @param master Master handle.
 * @param alias Slave alias (0 if not used).
 * @param position Ring position index (0, 1, 2...).
 * @param vendor_id Vendor ID of the slave device.
 * @param product_code Product code of the slave device.
 * @return Espec_Slave_t handle or NULL on failure.
 */
Espec_Slave_t Espec_slave_config(Espec_Master_t master, 
                                 uint16_t alias, 
                                 uint16_t position, 
                                 uint32_t vendor_id, 
                                 uint32_t product_code);

/**
 * @brief Configures Sync Manager watchdog parameters.
 * @param slave Slave handle.
 * @param watchdog_divider Watchdog divider.
 * @param watchdog_intervals Watchdog intervals.
 */
int Espec_slave_config_watchdog(Espec_Slave_t slave, 
                                uint16_t watchdog_divider, 
                                uint16_t watchdog_intervals);

/**
 * @brief Configures Distributed Clocks (DC) for precision synchronization (drives).
 * @param slave Slave handle.
 * @param assign_activate DC assign activate mask (e.g. 0x0300).
 * @param sync0_cycle SYNC0 cycle time in nanoseconds.
 * @param sync0_shift SYNC0 shift time in nanoseconds.
 * @param sync1_cycle SYNC1 cycle time in nanoseconds.
 * @param sync1_shift SYNC1 shift time in nanoseconds.
 * @return 0 on success, negative error code on failure.
 */
int Espec_slave_config_dc(Espec_Slave_t slave, 
                         uint16_t assign_activate, 
                         uint32_t sync0_cycle, 
                         int32_t sync0_shift,
                         uint32_t sync1_cycle,
                         int32_t sync1_shift);

/**
 * @brief Registers a PDO entry into the domain and assigns memory offset.
 * @param slave Slave handle.
 * @param index PDO Index (e.g. 0x6040, 0x6000).
 * @param subindex PDO Subindex (e.g. 0x00, 0x01).
 * @param bit_length Data bit length (e.g. 1, 8, 16, 32).
 * @return Espec_PDO_t handle or NULL on failure.
 */
Espec_PDO_t Espec_slave_register_pdo(Espec_Slave_t slave, 
                                     uint16_t index, 
                                     uint8_t subindex, 
                                     uint8_t bit_length);

/**
 * @brief Adds a startup SDO configuration parameter (written during PREOP->SAFEOP).
 * @param slave Slave handle.
 * @param index SDO Index.
 * @param subindex SDO Subindex.
 * @param data Pointer to parameter data.
 * @param size Parameter size in bytes (1, 2, 4...).
 * @return 0 on success, negative error code on failure.
 */
int Espec_slave_config_sdo(Espec_Slave_t slave, 
                           uint16_t index, 
                           uint8_t subindex, 
                           const void *data, 
                           size_t size);

/**
 * @brief Helper functions for 8, 16, 32-bit startup SDOs.
 */
int Espec_slave_config_sdo8(Espec_Slave_t slave, uint16_t index, uint8_t subindex, uint8_t value);
int Espec_slave_config_sdo16(Espec_Slave_t slave, uint16_t index, uint8_t subindex, uint16_t value);
int Espec_slave_config_sdo32(Espec_Slave_t slave, uint16_t index, uint8_t subindex, uint32_t value);

/**
 * @brief Reads current AL state of a configured slave.
 * @param slave Slave handle.
 * @return Espec_Slave_State_t (INIT, PREOP, SAFEOP, OP).
 */
Espec_Slave_State_t Espec_slave_get_state(Espec_Slave_t slave);


/****************=============================================================
 * 5. PROCESS DATA READ / WRITE APIS (CYCLIC LOOP SAFE)
 * ==========================================================================*/

/* Typed Read Functions */
uint8_t  Espec_read_u8(Espec_PDO_t pdo);
uint16_t Espec_read_u16(Espec_PDO_t pdo);
uint32_t Espec_read_u32(Espec_PDO_t pdo);
int8_t   Espec_read_s8(Espec_PDO_t pdo);
int16_t  Espec_read_s16(Espec_PDO_t pdo);
int32_t  Espec_read_s32(Espec_PDO_t pdo);

/**
 * @brief Reads a single bit from a bit-oriented PDO entry.
 */
bool Espec_read_bit(Espec_PDO_t pdo);

/* Typed Write Functions */
void Espec_write_u8(Espec_PDO_t pdo, uint8_t value);
void Espec_write_u16(Espec_PDO_t pdo, uint16_t value);
void Espec_write_u32(Espec_PDO_t pdo, uint32_t value);
void Espec_write_s8(Espec_PDO_t pdo, int8_t value);
void Espec_write_s16(Espec_PDO_t pdo, int16_t value);
void Espec_write_s32(Espec_PDO_t pdo, int32_t value);

/**
 * @brief Writes a single bit to a bit-oriented PDO entry.
 */
void Espec_write_bit(Espec_PDO_t pdo, bool value);


/****************=============================================================
 * 6. CoE SDO REQUEST APIS (CANopen over EtherCAT)
 * ==========================================================================*/

/**
 * @brief Creates an asynchronous SDO request handle for a slave.
 */
Espec_SDO_Req_t Espec_sdo_create(Espec_Slave_t slave, uint16_t index, uint8_t subindex, size_t max_size);
int             Espec_sdo_write_async(Espec_SDO_Req_t sdo, const void *data, size_t size);
int             Espec_sdo_read_async(Espec_SDO_Req_t sdo);
Espec_SDO_State_t Espec_sdo_get_state(Espec_SDO_Req_t sdo);
int             Espec_sdo_get_data(Espec_SDO_Req_t sdo, void *out_data, size_t *out_size);

/* Master Direct Blocking SDO Read/Write (Non-realtime thread) */
int Espec_master_sdo_download(Espec_Master_t master, uint16_t position, uint16_t index, uint8_t subindex, const void *data, size_t size, uint32_t *abort_code);
int Espec_master_sdo_upload(Espec_Master_t master, uint16_t position, uint16_t index, uint8_t subindex, void *target, size_t target_size, size_t *result_size, uint32_t *abort_code);

/* Synchronous Helper */
int Espec_sdo_write_blocking(Espec_Slave_t slave, uint16_t index, uint8_t subindex, const void *data, size_t size, uint32_t timeout_ms);


/****************=============================================================
 * 7. SoE IDN REQUEST APIS (Sercos over EtherCAT)
 * ==========================================================================*/

/**
 * @brief Reads a SERCOS IDN parameter synchronously from a drive.
 */
int Espec_soe_read_idn_blocking(Espec_Master_t master, uint16_t position, uint8_t drive_no, uint16_t idn, void *target, size_t target_size, size_t *result_size, uint16_t *error_code);

/**
 * @brief Writes a SERCOS IDN parameter synchronously to a drive.
 */
int Espec_soe_write_idn_blocking(Espec_Master_t master, uint16_t position, uint8_t drive_no, uint16_t idn, const void *data, size_t size, uint16_t *error_code);

#ifdef __cplusplus
}
#endif

#endif /* ESPEC_ETHERCAT_H */
