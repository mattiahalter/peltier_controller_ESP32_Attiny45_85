/*
 * ATtiny45 Driver - I2C Priority Version - 3 SENSORS + SAFETY
 * 1-Wire only runs at startup to identify sensors
 * Temperature updates happen on-demand via I2C command
 * SAFETY: Non-blocking temperature checks in main loop
 * PB1 = PWM output (Timer1 OC1A)
 * PB4 = 1-Wire temperature sensors (3 sensors)
 * 
 * FIXED ISSUES:
 * - ROM register address collision (0x22) resolved
 * - Sensor 3 ROM now at 0x28-0x2F
 * - Non-destructive ROM marking during assignment
 * - Explicit ROM variable initialization
 */


 #include <avr/io.h>
 #include <avr/interrupt.h>
 #include <util/delay.h>
 #include <TinyWireS.h>
 
 // I2C address set via build flag in platformio.ini
 #ifndef I2C_SLAVE_ADDRESS
 #define I2C_SLAVE_ADDRESS 0x22  // Default fallback
 #endif
 
 // Optional: ROM addresses for specific sensor assignment
 // If not defined, sensors are assigned in discovery order
 // Format: 0x28, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF, 0x00
 #ifdef ROM_MOSFET
 uint8_t rom_mosfet_expected[8] = {ROM_MOSFET};
 #else
 uint8_t rom_mosfet_expected[8] = {0};
 #endif
 
 #ifdef ROM_INDUCTOR1
 uint8_t rom_inductor1_expected[8] = {ROM_INDUCTOR1};
 #else
 uint8_t rom_inductor1_expected[8] = {0};
 #endif
 
 #ifdef ROM_INDUCTOR2
 uint8_t rom_inductor2_expected[8] = {ROM_INDUCTOR2};
 #else
 uint8_t rom_inductor2_expected[8] = {0};
 #endif
 
 #define PWM_PIN     PB1
 #define RELAY_PIN   PB3
 #define ONEWIRE_PIN PB4
 
 #define CMD_READ_TEMP 0xFF
 
 // SAFETY THRESHOLDS
 #define TEMP_CRITICAL  (100 * 16)  // 100°C - immediate shutdown
 #define TEMP_WARNING   (80 * 16)   // 80°C - warning flag
 #define TEMP_RECOVERY  (70 * 16)   // 70°C - allow recovery
 
 volatile uint8_t pwm_duty = 191;
 volatile uint8_t relay_state = 0;
 volatile uint8_t status_reg = 0;
 volatile int16_t temp_sensor1 = 0;  // MOSFET
 volatile int16_t temp_sensor2 = 0;  // Inductor 1
 volatile int16_t temp_sensor3 = 0;  // Inductor 2
 volatile uint8_t i2c_reg = 0;
 volatile uint8_t temp_read_requested = 0;
 volatile uint8_t i2c_response = 0;
 volatile uint8_t safety_shutdown = 0;  // Safety shutdown flag
 

 // Temporary storage for discovered ROMs (before assignment)
uint8_t discovered_roms[3][8];  // Up to 3 sensors
uint8_t discovered_count = 0;
uint8_t assigned_flags = 0;  // Bit 0=sensor1, 1=sensor2, 2=sensor3
uint8_t rom_used[3] = {0, 0, 0};  // FIXED: Non-destructive ROM marking


 uint8_t rom_sensor1[8] = {0};
 uint8_t rom_sensor2[8] = {0};
 uint8_t rom_sensor3[8] = {0};
 uint8_t sensor_count = 0;
 uint8_t debug_search_result = 0;
 uint8_t debug_rom_checksum = 0;
 
 // ROM bytes for I2C access (sensor 1) - Registers 0x08-0x0F
 volatile uint8_t rom1_byte_0 = 0;
 volatile uint8_t rom1_byte_1 = 0;
 volatile uint8_t rom1_byte_2 = 0;
 volatile uint8_t rom1_byte_3 = 0;
 volatile uint8_t rom1_byte_4 = 0;
 volatile uint8_t rom1_byte_5 = 0;
 volatile uint8_t rom1_byte_6 = 0;
 volatile uint8_t rom1_byte_7 = 0;
 
 // Sensor 2 ROM bytes - Registers 0x18-0x1F
 volatile uint8_t rom2_byte_0 = 0;
 volatile uint8_t rom2_byte_1 = 0;
 volatile uint8_t rom2_byte_2 = 0;
 volatile uint8_t rom2_byte_3 = 0;
 volatile uint8_t rom2_byte_4 = 0;
 volatile uint8_t rom2_byte_5 = 0;
 volatile uint8_t rom2_byte_6 = 0;
 volatile uint8_t rom2_byte_7 = 0;
 
 // Sensor 3 ROM bytes - FIXED: Moved to 0x28-0x2F to avoid collision with I2C address 0x22
 volatile uint8_t rom3_byte_0 = 0;
 volatile uint8_t rom3_byte_1 = 0;
 volatile uint8_t rom3_byte_2 = 0;
 volatile uint8_t rom3_byte_3 = 0;
 volatile uint8_t rom3_byte_4 = 0;
 volatile uint8_t rom3_byte_5 = 0;
 volatile uint8_t rom3_byte_6 = 0;
 volatile uint8_t rom3_byte_7 = 0;
 
 // Safety monitoring state
 uint8_t safety_check_counter = 0;
 uint32_t loop_counter = 0;
 
 // Helper: Compare two ROM addresses
 uint8_t rom_match(uint8_t* rom1, uint8_t* rom2) {
     // If rom2 is all zeros, it's not specified
     uint8_t is_zero = 1;
     for (uint8_t i = 0; i < 8; i++) {
         if (rom2[i] != 0) {
             is_zero = 0;
             break;
         }
     }
     if (is_zero) return 0;  // Not specified
     
     // Otherwise compare all bytes
     for (uint8_t i = 0; i < 8; i++) {
         if (rom1[i] != rom2[i]) return 0;
     }
     return 1;  // Match!
 }
 
 // ================= 1-WIRE (MINIMAL) =================
 inline void ow_low() {
     DDRB |= (1 << ONEWIRE_PIN);
     PORTB &= ~(1 << ONEWIRE_PIN);
 }
 
 inline void ow_release() {
     DDRB &= ~(1 << ONEWIRE_PIN);
     PORTB |= (1 << ONEWIRE_PIN);
 }
 
 inline uint8_t ow_read() {
     return (PINB & (1 << ONEWIRE_PIN)) != 0;
 }
 
 uint8_t ow_reset() {
     uint8_t p;
     cli();
     ow_low();
     _delay_us(480);
     ow_release();
     _delay_us(70);
     p = !ow_read();
     _delay_us(410);
     sei();
     return p;
 }
 
 void ow_write_bit(uint8_t b) {
     cli();
     if (b) {
         ow_low();
         _delay_us(6);
         ow_release();
         _delay_us(64);
     } else {
         ow_low();
         _delay_us(60);
         ow_release();
         _delay_us(10);
     }
     sei();
 }
 
 uint8_t ow_read_bit() {
     uint8_t b;
     cli();
     ow_low();
     _delay_us(6);
     ow_release();
     _delay_us(9);
     b = ow_read();
     _delay_us(55);
     sei();
     return b;
 }
 
 void ow_write_byte(uint8_t byte) {
     for (uint8_t i = 0; i < 8; i++) {
         ow_write_bit(byte & 0x01);
         byte >>= 1;
     }
 }
 
 uint8_t ow_read_byte() {
     uint8_t byte = 0;
     for (uint8_t i = 0; i < 8; i++) {
         byte >>= 1;
         if (ow_read_bit()) byte |= 0x80;
     }
     return byte;
 }
 
 uint8_t ow_crc8(uint8_t *data, uint8_t len) {
     uint8_t crc = 0;
     for (uint8_t i = 0; i < len; i++) {
         uint8_t inbyte = data[i];
         for (uint8_t j = 0; j < 8; j++) {
             uint8_t mix = (crc ^ inbyte) & 0x01;
             crc >>= 1;
             if (mix) crc ^= 0x8C;
             inbyte >>= 1;
         }
     }
     return crc;
 }
 
 // Helper: Assign a ROM to a specific sensor slot
void assign_rom_to_slot(uint8_t slot, uint8_t* rom) {
    if (slot == 0) {  // MOSFET (sensor1)
        for (uint8_t i = 0; i < 8; i++) rom_sensor1[i] = rom[i];
        rom1_byte_0 = rom[0];
        rom1_byte_1 = rom[1];
        rom1_byte_2 = rom[2];
        rom1_byte_3 = rom[3];
        rom1_byte_4 = rom[4];
        rom1_byte_5 = rom[5];
        rom1_byte_6 = rom[6];
        rom1_byte_7 = rom[7];
    } else if (slot == 1) {  // Inductor 1 (sensor2)
        for (uint8_t i = 0; i < 8; i++) rom_sensor2[i] = rom[i];
        rom2_byte_0 = rom[0];
        rom2_byte_1 = rom[1];
        rom2_byte_2 = rom[2];
        rom2_byte_3 = rom[3];
        rom2_byte_4 = rom[4];
        rom2_byte_5 = rom[5];
        rom2_byte_6 = rom[6];
        rom2_byte_7 = rom[7];
    } else if (slot == 2) {  // Inductor 2 (sensor3)
        for (uint8_t i = 0; i < 8; i++) rom_sensor3[i] = rom[i];
        rom3_byte_0 = rom[0];
        rom3_byte_1 = rom[1];
        rom3_byte_2 = rom[2];
        rom3_byte_3 = rom[3];
        rom3_byte_4 = rom[4];
        rom3_byte_5 = rom[5];
        rom3_byte_6 = rom[6];
        rom3_byte_7 = rom[7];
    }
}

// Full SEARCH ROM algorithm with ROM matching
void ow_search_sensors() {
    uint8_t rom[8];
    uint8_t last_discrepancy = 0;
    discovered_count = 0;
    assigned_flags = 0;
    
    // FIXED: Initialize rom_used array
    for (uint8_t i = 0; i < 3; i++) {
        rom_used[i] = 0;
    }
    
    bool search_complete = false;
    
    // PHASE 1: Discover all ROMs
    while (!search_complete && discovered_count < 3) {
        uint8_t discrepancy_marker = 0;
        
        if (!ow_reset()) {
            debug_search_result = 21;
            break;
        }
        
        ow_write_byte(0xF0);  // SEARCH ROM command
        
        for (uint8_t bit_position = 1; bit_position <= 64; bit_position++) {
            uint8_t search_direction;
            uint8_t id_bit = ow_read_bit();
            uint8_t cmp_id_bit = ow_read_bit();
            
            if (id_bit && cmp_id_bit) {
                debug_search_result = 22;
                break;
            }
            
            if (id_bit != cmp_id_bit) {
                search_direction = id_bit;
            } else {
                if (bit_position < last_discrepancy) {
                    uint8_t byte_pos = (bit_position - 1) >> 3;
                    uint8_t bit_pos = (bit_position - 1) & 0x07;
                    search_direction = (rom[byte_pos] >> bit_pos) & 0x01;
                } else if (bit_position == last_discrepancy) {
                    search_direction = 1;
                } else {
                    search_direction = 0;
                }
                
                if (search_direction == 0) {
                    discrepancy_marker = bit_position;
                }
            }
            
            uint8_t byte_pos = (bit_position - 1) >> 3;
            uint8_t bit_pos = (bit_position - 1) & 0x07;
            
            if (search_direction) {
                rom[byte_pos] |= (1 << bit_pos);
            } else {
                rom[byte_pos] &= ~(1 << bit_pos);
            }
            
            ow_write_bit(search_direction);
        }
        
        // Valid ROM found?
        if (ow_crc8(rom, 7) == rom[7] && rom[0] == 0x28) {
            // Save to discovered list
            for (uint8_t i = 0; i < 8; i++) {
                discovered_roms[discovered_count][i] = rom[i];
            }
            discovered_count++;
            debug_search_result = 3;
        } else {
            debug_search_result = 23;
        }
        
        last_discrepancy = discrepancy_marker;
        if (last_discrepancy == 0) search_complete = true;
    }
    
    // PHASE 2: Assign ROMs to slots
    // First pass: Match specified ROMs
    for (uint8_t i = 0; i < discovered_count; i++) {
        // Check if matches MOSFET ROM
        if (!(assigned_flags & 0x01) && rom_match(discovered_roms[i], rom_mosfet_expected)) {
            assign_rom_to_slot(0, discovered_roms[i]);
            assigned_flags |= 0x01;
            rom_used[i] = 1;  // FIXED: Non-destructive marking
            continue;
        }
        
        // Check if matches Inductor 1 ROM
        if (!(assigned_flags & 0x02) && rom_match(discovered_roms[i], rom_inductor1_expected)) {
            assign_rom_to_slot(1, discovered_roms[i]);
            assigned_flags |= 0x02;
            rom_used[i] = 1;  // FIXED: Non-destructive marking
            continue;
        }
        
        // Check if matches Inductor 2 ROM
        if (!(assigned_flags & 0x04) && rom_match(discovered_roms[i], rom_inductor2_expected)) {
            assign_rom_to_slot(2, discovered_roms[i]);
            assigned_flags |= 0x04;
            rom_used[i] = 1;  // FIXED: Non-destructive marking
            continue;
        }
    }
    
    // Second pass: Assign remaining unmatched ROMs to empty slots
    uint8_t next_slot = 0;
    for (uint8_t i = 0; i < discovered_count; i++) {
        // FIXED: Skip if already assigned using rom_used array
        if (rom_used[i]) continue;
        
        // Find next empty slot
        while (next_slot < 3 && (assigned_flags & (1 << next_slot))) {
            next_slot++;
        }
        
        if (next_slot < 3) {
            assign_rom_to_slot(next_slot, discovered_roms[i]);
            assigned_flags |= (1 << next_slot);
            rom_used[i] = 1;
            next_slot++;
        }
    }
    
    // Set sensor count based on assigned flags
    sensor_count = 0;
    if (assigned_flags & 0x01) sensor_count++;
    if (assigned_flags & 0x02) sensor_count++;
    if (assigned_flags & 0x04) sensor_count++;
    
    if (sensor_count > 0) {
        status_reg &= ~0x01;
    } else {
        status_reg |= 0x01;
    }
}
 
 // Quick non-blocking safety check
 // Only reads one sensor at a time to avoid blocking I2C for too long
 void safety_check_quick() {
     // Check current temperature readings against safety limits
     // This uses the LAST read values, doesn't perform a new read
     
     uint8_t any_critical = 0;
     uint8_t any_warning = 0;
     
     // Check all 3 sensors
     if (temp_sensor1 > TEMP_CRITICAL || 
         temp_sensor2 > TEMP_CRITICAL || 
         temp_sensor3 > TEMP_CRITICAL) {
         any_critical = 1;
     }
     
     if (temp_sensor1 > TEMP_WARNING || 
         temp_sensor2 > TEMP_WARNING || 
         temp_sensor3 > TEMP_WARNING) {
         any_warning = 1;
     }
     
     // CRITICAL: Immediate shutdown
     if (any_critical) {
         pwm_duty = 0;  // Stop PWM immediately
         safety_shutdown = 1;
         status_reg |= 0x02;  // Set overheat flag
     }
     // WARNING: Set flag but allow ESP32 to control
     else if (any_warning) {
         status_reg |= 0x02;
     }
     // RECOVERY: Allow restart if temp dropped
     else if (temp_sensor1 < TEMP_RECOVERY && 
              temp_sensor2 < TEMP_RECOVERY && 
              temp_sensor3 < TEMP_RECOVERY) {
         safety_shutdown = 0;
         status_reg &= ~0x02;
     }
 }
 
 // Read temperature - called ONLY when ESP32 requests it
 void ow_read_temp_blocking() {
     uint8_t scratchpad[9];
     
     // Start conversion - broadcast to all sensors
     if (!ow_reset()) {
         status_reg |= 0x01;
         return;
     }
     
     ow_write_byte(0xCC);  // SKIP ROM (broadcasts to all)
     ow_write_byte(0x44);  // CONVERT T
     
     // Wait for conversion
     _delay_ms(750);
     
     // Read SENSOR 1
     if (sensor_count >= 1) {
         if (!ow_reset()) {
             status_reg |= 0x01;
             return;
         }
         
         ow_write_byte(0x55);  // MATCH ROM
         for (uint8_t i = 0; i < 8; i++) {
             ow_write_byte(rom_sensor1[i]);
         }
         ow_write_byte(0xBE);  // READ SCRATCHPAD
         
         for (uint8_t i = 0; i < 9; i++) {
             scratchpad[i] = ow_read_byte();
         }
         
         if (ow_crc8(scratchpad, 8) == scratchpad[8]) {
             temp_sensor1 = (scratchpad[1] << 8) | scratchpad[0];
         } else {
             status_reg |= 0x01;
             return;
         }
     }
     
     // Read SENSOR 2
     if (sensor_count >= 2) {
         if (!ow_reset()) {
             status_reg |= 0x01;
             return;
         }
         
         ow_write_byte(0x55);  // MATCH ROM
         for (uint8_t i = 0; i < 8; i++) {
             ow_write_byte(rom_sensor2[i]);
         }
         ow_write_byte(0xBE);  // READ SCRATCHPAD
         
         for (uint8_t i = 0; i < 9; i++) {
             scratchpad[i] = ow_read_byte();
         }
         
         if (ow_crc8(scratchpad, 8) == scratchpad[8]) {
             temp_sensor2 = (scratchpad[1] << 8) | scratchpad[0];
         } else {
             status_reg |= 0x01;
             return;
         }
     }
     
     // Read SENSOR 3
     if (sensor_count >= 3) {
         if (!ow_reset()) {
             status_reg |= 0x01;
             return;
         }
         
         ow_write_byte(0x55);  // MATCH ROM
         for (uint8_t i = 0; i < 8; i++) {
             ow_write_byte(rom_sensor3[i]);
         }
         ow_write_byte(0xBE);  // READ SCRATCHPAD
         
         for (uint8_t i = 0; i < 9; i++) {
             scratchpad[i] = ow_read_byte();
         }
         
         if (ow_crc8(scratchpad, 8) == scratchpad[8]) {
             temp_sensor3 = (scratchpad[1] << 8) | scratchpad[0];
         } else {
             status_reg |= 0x01;
             return;
         }
     }
     
     // Clear error if we got here successfully
     status_reg &= ~0x01;
     
     // Perform safety check with new values
     safety_check_quick();
 }
 
 // ================= I2C =================
 void i2c_receive(uint8_t count) {
     if (!count) return;
     i2c_reg = TinyWireS.read();
     
     // PRE-LOAD the response NOW so i2c_request() is instant
     if (i2c_reg == 0x00) i2c_response = pwm_duty;
     else if (i2c_reg == 0x01) i2c_response = relay_state;
     else if (i2c_reg == 0x02) i2c_response = status_reg;
     else if (i2c_reg == 0x03) i2c_response = sensor_count;
     else if (i2c_reg == 0x04) i2c_response = debug_search_result;
     else if (i2c_reg == 0x05) i2c_response = 0;
     else if (i2c_reg == 0x06) i2c_response = debug_rom_checksum;
     
     // Sensor 1 ROM at 0x08-0x0F
     else if (i2c_reg == 0x08) i2c_response = rom1_byte_0;
     else if (i2c_reg == 0x09) i2c_response = rom1_byte_1;
     else if (i2c_reg == 0x0A) i2c_response = rom1_byte_2;
     else if (i2c_reg == 0x0B) i2c_response = rom1_byte_3;
     else if (i2c_reg == 0x0C) i2c_response = rom1_byte_4;
     else if (i2c_reg == 0x0D) i2c_response = rom1_byte_5;
     else if (i2c_reg == 0x0E) i2c_response = rom1_byte_6;
     else if (i2c_reg == 0x0F) i2c_response = rom1_byte_7;
     
     // Sensor 1 Temperature at 0x10-0x11
     else if (i2c_reg == 0x10) i2c_response = temp_sensor1 & 0xFF;
     else if (i2c_reg == 0x11) i2c_response = temp_sensor1 >> 8;
     
     // Sensor 2 Temperature at 0x12-0x13
     else if (i2c_reg == 0x12) i2c_response = temp_sensor2 & 0xFF;
     else if (i2c_reg == 0x13) i2c_response = temp_sensor2 >> 8;
     
     // Sensor 3 Temperature at 0x14-0x15
     else if (i2c_reg == 0x14) i2c_response = temp_sensor3 & 0xFF;
     else if (i2c_reg == 0x15) i2c_response = temp_sensor3 >> 8;
     
     // Sensor 2 ROM at 0x18-0x1F
     else if (i2c_reg == 0x18) i2c_response = rom2_byte_0;
     else if (i2c_reg == 0x19) i2c_response = rom2_byte_1;
     else if (i2c_reg == 0x1A) i2c_response = rom2_byte_2;
     else if (i2c_reg == 0x1B) i2c_response = rom2_byte_3;
     else if (i2c_reg == 0x1C) i2c_response = rom2_byte_4;
     else if (i2c_reg == 0x1D) i2c_response = rom2_byte_5;
     else if (i2c_reg == 0x1E) i2c_response = rom2_byte_6;
     else if (i2c_reg == 0x1F) i2c_response = rom2_byte_7;
     
     // FIXED: Sensor 3 ROM moved to 0x28-0x2F (was 0x20-0x27 which collided with 0x22)
     else if (i2c_reg == 0x28) i2c_response = rom3_byte_0;
     else if (i2c_reg == 0x29) i2c_response = rom3_byte_1;
     else if (i2c_reg == 0x2A) i2c_response = rom3_byte_2;
     else if (i2c_reg == 0x2B) i2c_response = rom3_byte_3;
     else if (i2c_reg == 0x2C) i2c_response = rom3_byte_4;
     else if (i2c_reg == 0x2D) i2c_response = rom3_byte_5;
     else if (i2c_reg == 0x2E) i2c_response = rom3_byte_6;
     else if (i2c_reg == 0x2F) i2c_response = rom3_byte_7;
     
     else i2c_response = 0xFF;
     
     if (count > 1) {
         uint8_t val = TinyWireS.read();
         if (i2c_reg == 0x00) {
             // Only allow PWM change if not in safety shutdown
             if (!safety_shutdown) {
                 pwm_duty = val;
             }
         }
         else if (i2c_reg == 0x01) relay_state = val ? 1 : 0;
         else if (i2c_reg == CMD_READ_TEMP) temp_read_requested = 1;
     }
 }
 
 void i2c_request() {
     // ABSOLUTE MINIMUM - just write and return
     TinyWireS.write(i2c_response);
 }
 
 // ================= PWM & RELAY =================
 void pwm_init() {
     DDRB |= (1 << PWM_PIN);  // PB1 as output
     
     PLLCSR = 0;
     GTCCR = 0;
     
     // Use Timer1 OC1A (PB1) for PWM
     TCCR1 = (1 << PWM1A)      // Enable PWM on OC1A (PB1)
           | (1 << COM1A1)     // Non-inverting mode
           | (1 << CS10);      // No prescaler
     
     OCR1C = 199;              // TOP value (20kHz at 4MHz)
     OCR1A = pwm_duty;   // Inverted duty cycle
     
     TCNT1 = 0;                // Reset counter
 }
 
 // ================= MAIN =================
 int main(void) {
     CLKPR = (1 << CLKPCE);
     CLKPR = (1 << CLKPS0);  // 4 MHz
     
     // FIXED: Explicitly initialize all ROM byte variables to 0
     rom1_byte_0 = rom1_byte_1 = rom1_byte_2 = rom1_byte_3 = 0;
     rom1_byte_4 = rom1_byte_5 = rom1_byte_6 = rom1_byte_7 = 0;
     rom2_byte_0 = rom2_byte_1 = rom2_byte_2 = rom2_byte_3 = 0;
     rom2_byte_4 = rom2_byte_5 = rom2_byte_6 = rom2_byte_7 = 0;
     rom3_byte_0 = rom3_byte_1 = rom3_byte_2 = rom3_byte_3 = 0;
     rom3_byte_4 = rom3_byte_5 = rom3_byte_6 = rom3_byte_7 = 0;
     
     pwm_init();
     DDRB |= (1 << RELAY_PIN);  // Setup relay pin
     ow_release();
     
     // Initialize I2C FIRST
     sei();
     TinyWireS.begin(I2C_SLAVE_ADDRESS);
     TinyWireS.onReceive(i2c_receive);
     TinyWireS.onRequest(i2c_request);
     
     // Then identify sensors using proper SEARCH ROM algorithm
     _delay_ms(1000);
     ow_search_sensors();
     
     // Main loop: I2C priority + safety monitoring
     while (1) {
         TinyWireS_stop_check();
         
         // Update PWM - safety_shutdown will prevent changes if needed
         if (safety_shutdown) {
             OCR1A = 255;  // Force PWM off in shutdown
         } else {
             OCR1A = pwm_duty;
         }
         
         // Update relay
         if (relay_state) {
             PORTB |= (1 << RELAY_PIN);
             status_reg |= 0x04;
         } else {
             PORTB &= ~(1 << RELAY_PIN);
             status_reg &= ~0x04;
         }
         
         // Perform quick safety check every ~65k loops (~16ms at 4MHz)
         // This doesn't block, just checks existing temperature values
         loop_counter++;
         if ((loop_counter & 0xFFFF) == 0) {
             safety_check_quick();
         }
         
         // Only read temperature when ESP32 explicitly requests it
         if (temp_read_requested) {
             temp_read_requested = 0;
             ow_read_temp_blocking();  // This blocks for 750ms but only when requested
         }
         
         // NO DELAY - TinyWireS needs maximum CPU time
     }
     
     return 0;
 }
