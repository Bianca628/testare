#ifndef CONFIG_H
#define CONFIG_H

#include "pico/stdlib.h"

// PINI HARDWARE
#define TRIG_PIN        14
#define ECHO_PIN        15
#define RELAY_PIN       16
#define BUZZER_PIN      17
#define BUTTON_PIN      20
#define SOIL_ADC_PIN    26

extern const uint DIGIT_PINS[4];
extern const uint SEGMENT_PINS[8];

#define I2C_PORT    i2c1
#define LCD_SDA_PIN 18
#define LCD_SCL_PIN 19
#define LCD_ADDR    0x27

//  PRAGURI 
#define INALTIME_REZERVOR_CM     20.0f  
#define RAZA_REZERVOR_CM         8.0f   
#define PRAG_REZERVOR_MINIM_CM   16.0f  
#define PRAG_REZERVOR_GOL_CM     10.0f  

#define PRAG_VOLUM_MINIM_ML      300    
#define PRAG_SOL_USCAT           1500
#define PRAG_ERR_SOL_CONECTAT     50     
#define LIMITA_MAX_CICLURI_UDARE  3      

#define TIMP_UDARE_MS           2000ULL   
#define TIMP_PAUZA_MS          10000ULL   

// STĂRI SISTEM 
typedef enum { POMPA_GATA = 0, POMPA_UDARE, POMPA_PAUZA, POMPA_BLOCATA_AVARIE } StarePompa;
typedef enum { LCD_SOL_OPTIM = 0, LCD_UDARE_ACTIVA, LCD_PAUZA_FILTRARE, LCD_REZERVOR_GOL, LCD_ERR_SOL_HARDWARE, LCD_ERR_SONIC_HARDWARE, LCD_ERR_TIMEOUT_UDARE, LCD_NEINIT = -1 } StareLCD;

// VARIABILE PARTAJATE INTER-MODULE 
extern volatile uint16_t soil_raw_avg;
extern bool lcd_prezent;

#endif