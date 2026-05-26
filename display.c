#include "display.h"
#include "hardware/i2c.h"

const uint DIGIT_PINS[4]   = {2, 3, 4, 5};
const uint SEGMENT_PINS[8] = {6, 7, 8, 9, 10, 11, 12, 13};
bool lcd_prezent = false;

//constantele de protocol pentru driver ul LCD
#define LCD_CMD_CLEAR       0x01 
#define LCD_BIT_ENABLE      0x04 
#define LCD_BIT_BACKLIGHT   0x08
#define LCD_MODE_CMD        0
#define LCD_MODE_DATA       1

static const uint8_t SEG7[10][7] = {
    {1,1,1,1,1,1,0}, {0,1,1,0,0,0,0}, {1,1,0,1,1,0,1}, {1,1,1,1,0,0,1}, {0,1,1,0,0,1,1},
    {1,0,1,1,0,1,1}, {1,0,1,1,1,1,1}, {1,1,1,0,0,0,0}, {1,1,1,1,1,1,1}, {1,1,1,1,0,1,1}
};

static void lcd_send_nibble(uint8_t high, uint8_t low) {
    if (!lcd_prezent) return;
    uint8_t buf[4] = { high | LCD_BIT_ENABLE, high, low | LCD_BIT_ENABLE, low };
    if (i2c_write_timeout_us(I2C_PORT, LCD_ADDR, buf, 4, false, 20000) < 0) lcd_prezent = false;
}

static void lcd_send(uint8_t val, int mode) {
    uint8_t high = (uint8_t)(mode | (val & 0xF0)        | LCD_BIT_BACKLIGHT);
    uint8_t low  = (uint8_t)(mode | ((val << 4) & 0xF0) | LCD_BIT_BACKLIGHT);
    lcd_send_nibble(high, low);
}

static void lcd_clear(void) {
    lcd_send(LCD_CMD_CLEAR, LCD_MODE_CMD); sleep_ms(2);
}
static void lcd_cursor(int linie, int col) {
    uint8_t addr = (linie == 0) ? (0x80 + col) : (0xC0 + col); lcd_send(addr, LCD_MODE_CMD); 
}
static void lcd_print(const char *s) { 
    while (*s) lcd_send((uint8_t)*s++, LCD_MODE_DATA); 
}

static void lcd_init_driver(void) {
    lcd_send(0x03, LCD_MODE_CMD); lcd_send(0x03, LCD_MODE_CMD);
    lcd_send(0x03, LCD_MODE_CMD); lcd_send(0x02, LCD_MODE_CMD);
    lcd_send(0x28, LCD_MODE_CMD); lcd_send(0x0C, LCD_MODE_CMD);
    lcd_send(0x06, LCD_MODE_CMD); lcd_clear();
}

void setup_afisaje(void) {
    for (int i = 0; i < 4; i++) { gpio_init(DIGIT_PINS[i]); gpio_set_dir(DIGIT_PINS[i], GPIO_OUT); gpio_put(DIGIT_PINS[i], 1); }
    for (int i = 0; i < 8; i++) { gpio_init(SEGMENT_PINS[i]); gpio_set_dir(SEGMENT_PINS[i], GPIO_OUT); gpio_put(SEGMENT_PINS[i], 0); }
    uint8_t probe;
    if (i2c_read_timeout_us(I2C_PORT, LCD_ADDR, &probe, 1, false, 10000) >= 0) {
        lcd_prezent = true;
        lcd_init_driver();
        lcd_cursor(0, 0); lcd_print("SISTEM AUTOMAT");
        lcd_cursor(1, 0); lcd_print("SISTEM OPERATIONAL");
    }
}

void refresh_7seg(int numar) {
    int cifre[4] = {(numar / 1000) % 10, (numar / 100) % 10, (numar / 10) % 10, numar % 10};
    for (int d = 0; d < 4; d++) {
        for (int s = 0; s < 8; s++) gpio_put(SEGMENT_PINS[s], 0);
        for (int s = 0; s < 7; s++) gpio_put(SEGMENT_PINS[s], SEG7[cifre[d]][s]);
        gpio_put(DIGIT_PINS[d], 0); sleep_ms(2); gpio_put(DIGIT_PINS[d], 1);
    }
}

void actualizeaza_lcd(StareLCD stare_dorita) {
    static StareLCD stare_actuala = LCD_NEINIT;
    if (stare_actuala == stare_dorita || !lcd_prezent) return;
    
    lcd_clear();
    switch (stare_dorita) {
        case LCD_ERR_SOL_HARDWARE:   lcd_cursor(0, 0); lcd_print("ERR: SENZOR SOL");   lcd_cursor(1, 0); lcd_print("DECONECTAT/RUPT"); break;
        case LCD_ERR_SONIC_HARDWARE: lcd_cursor(0, 0); lcd_print("ERR: ULTRASONIC");   lcd_cursor(1, 0); lcd_print("FAULT/TIMEOUT  "); break;
        case LCD_ERR_TIMEOUT_UDARE:  lcd_cursor(0, 0); lcd_print("AVARIE: TIMEOUT");  lcd_cursor(1, 0); lcd_print("LIPSA DEBIT/FLW"); break;
        case LCD_REZERVOR_GOL:       lcd_cursor(0, 0); lcd_print("ATTN: REZERVOR");   lcd_cursor(1, 0); lcd_print("GOL! POMPA STOP"); break;
        case LCD_UDARE_ACTIVA:       lcd_cursor(0, 0); lcd_print("SOL USCAT!");        lcd_cursor(1, 0); lcd_print("PLANTA SE UDA..."); break;
        case LCD_PAUZA_FILTRARE:     lcd_cursor(0, 0); lcd_print("PAUZA FILTRARE");   lcd_cursor(1, 0); lcd_print("ASTEPTAM SOL..."); break;
        case LCD_SOL_OPTIM:          lcd_cursor(0, 0); lcd_print("SOL OPTIM");         lcd_cursor(1, 0); lcd_print("SISTEM READY"); break;
    }
    stare_actuala = stare_dorita;
}