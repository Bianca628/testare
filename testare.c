#include <stdio.h>
#include "config.h"
#include "display.h"
#include "sensors.h"
#include "pump_fsm.h"
#include "hardware/i2c.h"

int main(void) {
    stdio_init_all();

    i2c_init(I2C_PORT, 100 * 1000);//100 kHz
    gpio_set_function(LCD_SDA_PIN, GPIO_FUNC_I2C); 
    gpio_set_function(LCD_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(LCD_SDA_PIN); 
    gpio_pull_up(LCD_SCL_PIN);
    
    //10 ms pentru stabilizarea conexiunii
    sleep_ms(10);

    setup_afisaje(); 
    setup_senzori();
    setup_actuatori();

    //configurare periferice
    gpio_init(BUTTON_PIN); 
    gpio_set_dir(BUTTON_PIN, GPIO_IN); 
    gpio_pull_up(BUTTON_PIN);

    // variabile locale runtime
    uint32_t ts_senzori_tick = 0;
    bool sol_uscat = false, err_sol = false, err_sonic = false, critic_gol = false, err_timeout = false, alarma_mute = false;
    int distanta_cm = 0, volum_apa_ml = 0;
    uint16_t soil_raw = 0;

    while (true) {
        uint32_t timp_actual = to_ms_since_boot(get_absolute_time());

        // actualizare senzori la fiecare 200ms
        if (timp_actual - ts_senzori_tick >= 200) {
            ts_senzori_tick = timp_actual;
            actualizeaza_senzori(&distanta_cm, &volum_apa_ml, &soil_raw, &sol_uscat, &err_sol, &err_sonic, &critic_gol, timp_actual);
            
            // transmisie date pe Serial Monitor
            printf("Volum: %d ml | Dist: %d cm | Sol ADC: %u | Erori: [Sol:%d, Sonic:%d, Timeout:%d]\n", 
                    volum_apa_ml, distanta_cm, soil_raw, err_sol, err_sonic, err_timeout);
        }

        if (!gpio_get(BUTTON_PIN)) {
            if (err_timeout) { err_timeout = false; }
        }

        //rulare mașină de stări pompă
        bool eroare_critica = (critic_gol || err_sol || err_sonic || err_timeout);
        StarePompa s_pompa = ruleaza_fsm_pompa(sol_uscat, soil_raw, eroare_critica, &err_timeout, timp_actual);

        //actualizare afișaj LCD
        StareLCD lcd_stare_dorita = err_sol ? LCD_ERR_SOL_HARDWARE : (err_sonic ? LCD_ERR_SONIC_HARDWARE : (err_timeout ? LCD_ERR_TIMEOUT_UDARE : (critic_gol ? LCD_REZERVOR_GOL : (s_pompa == POMPA_UDARE ? LCD_UDARE_ACTIVA : (s_pompa == POMPA_PAUZA ? LCD_PAUZA_FILTRARE : LCD_SOL_OPTIM)))));
        actualizeaza_lcd(lcd_stare_dorita);

        //actualizare Buzzer
        actualizeaza_buzzer(eroare_critica, err_timeout, alarma_mute, timp_actual);

        //task sincron de multiplexare pe 7 Segmente
        refresh_7seg(volum_apa_ml);
    }
}