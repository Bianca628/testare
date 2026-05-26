#include "pump_fsm.h"
#include "hardware/pwm.h"

static StarePompa stare_pompa = POMPA_GATA;
static uint32_t ts_pompa = 0;
static uint32_t ts_buzzer = 0;
static uint32_t contor_cicluri_udare = 0;
static bool avea_sol_umidificat = false;

static void play_tone(uint frecventa_hz, uint durata_ms) {
    uint slice = pwm_gpio_to_slice_num(BUZZER_PIN);
    gpio_set_function(BUZZER_PIN, GPIO_FUNC_PWM);
    uint32_t divider = 125000000u / (frecventa_hz * 4096u);
    if (divider < 1) divider = 1;
    pwm_set_clkdiv(slice, (float)divider);
    pwm_set_wrap(slice, 4095);
    pwm_set_gpio_level(BUZZER_PIN, 3000);
    pwm_set_enabled(slice, true);
    sleep_ms(durata_ms);
    pwm_set_enabled(slice, false);
    gpio_set_function(BUZZER_PIN, GPIO_FUNC_SIO);
}

void setup_actuatori(void) {
    gpio_init(RELAY_PIN); gpio_set_dir(RELAY_PIN, GPIO_OUT);
    gpio_put(RELAY_PIN, 0); //initial off
}

StarePompa ruleaza_fsm_pompa(bool sol_uscat, uint16_t soil_raw, bool eroare_critica, bool *err_timeout, uint32_t timp) {
    if (eroare_critica) {
        gpio_put(RELAY_PIN, 0);
        stare_pompa = *err_timeout ? POMPA_BLOCATA_AVARIE : POMPA_GATA;
        return stare_pompa;
    }

    switch (stare_pompa) {
        case POMPA_GATA:
            if (sol_uscat) {
                stare_pompa = POMPA_UDARE; ts_pompa = timp;
                gpio_put(RELAY_PIN, 1); //pompa on
                contor_cicluri_udare++; avea_sol_umidificat = false;
            } else {
                gpio_put(RELAY_PIN, 0); contor_cicluri_udare = 0;
            }
            break;

        case POMPA_UDARE:
            if (soil_raw < (PRAG_SOL_USCAT - 50)) avea_sol_umidificat = true;
            if (timp - ts_pompa >= TIMP_UDARE_MS) {
                stare_pompa = POMPA_PAUZA; ts_pompa = timp;
                gpio_put(RELAY_PIN, 0); //pompa off
            }
            break;

        case POMPA_PAUZA:
            gpio_put(RELAY_PIN, 0);
            if (soil_raw < (PRAG_SOL_USCAT - 50)) avea_sol_umidificat = true;
            if (timp - ts_pompa >= TIMP_PAUZA_MS) {
                stare_pompa = POMPA_GATA;
                if (!avea_sol_umidificat && sol_uscat) {
                    if (contor_cicluri_udare >= LIMITA_MAX_CICLURI_UDARE) *err_timeout = true;
                } else {
                    contor_cicluri_udare = 0;
                }
            }
            break;

        case POMPA_BLOCATA_AVARIE:
            gpio_put(RELAY_PIN, 0);
            break;
    }
    return stare_pompa;
}

void actualizeaza_buzzer(bool eroare_critica, bool err_timeout, bool alarma_mute, uint32_t timp) {
    if (eroare_critica && !alarma_mute) {
        if (timp - ts_buzzer >= 1200) {
            ts_buzzer = timp;
            if (err_timeout) play_tone(2500, 300);
            else             play_tone(2000, 50);
        }
    }
}