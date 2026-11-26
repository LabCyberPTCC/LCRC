#pragma once

#define IR_SEND_PIN 4       // Must support PWM (~pin)
#define IR_FREQ 32900        // Frequency in Hz
//#define duty_cycle 127  // 0 to 255 

/* Protocol */
/*void distri_encode(uint32_t i) {
    analogWrite(output_pin, duty_cycle);    // Start bit
    delayMicroseconds(1666);
    uint8_t j;
    for(j=0; j<22; j++) {
        analogWrite(output_pin, !(i&1)?duty_cycle:0 );  // Send the last bit of the word
        delayMicroseconds(1666);
        i=i>>1; // Shift right (drop the last bit)
    }
    digitalWrite(output_pin, 0);

}*/

/* Codes for the EC-Remote*/
/* Each 1 or 0 is 1.66666ms long (300Hz) */
/*
    __    __      __
___|  |__|  |____|
   1.6 1.6
   <-3.2->
*/
uint16_t distech_bitlen  = 1665;
/* Lights, 2 codes sended except for light 1... */
uint32_t lights_plus     = 0x286141; // 0x082141
uint32_t lights_minus    = 0x2A4141; // 0x1A6141; // 0x2A2141 0x2A4141
uint32_t light_1_minus   = 0x1A6141;
uint32_t light_1_plus    = 0x286141;
uint32_t light_2_minus   = 0x1A5141; // 0x2A1141
uint32_t light_2_plus    = 0x285141; // 0x081141

/* Fan */
uint32_t fan_auto        = 0x3D0900;
uint32_t fan_off         = 0x3E0100;
uint32_t fan_1           = 0x3D2100;
uint32_t fan_2           = 0x3D1100;
uint32_t fan_3           = 0x3F3100;

/* Temperatures */
uint32_t temp_p3         = 0x3F3200;
uint32_t temp_p2         = 0x3FAB00;
uint32_t temp_p1         = 0x3D2200;
uint32_t temp_0          = 0x3E0200;
uint32_t temp_m1         = 0x3EBE00;
uint32_t temp_m2         = 0x3C9E00;
uint32_t temp_m3         = 0x3CAE00;

/* Stores */
uint32_t stores_up       = 0x080341;
uint32_t stores_down     = 0x1B0341;
uint32_t store_1_down    = 0x3B2341;
uint32_t store_1_up      = 0x1A2341;
uint32_t store_2_down    = 0x1A1341;
uint32_t store_2_up      = 0x3B1341;

/* presence */
uint32_t exit_room       = 0x3D0300;
uint32_t enter_room      = 0x3F2300;