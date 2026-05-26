#include "sensors.h"
#include "hardware/adc.h"
#include "hardware/dma.h"
#include "hardware/irq.h"
#include "hardware/sync.h"

#define ADC_SAMPLES 10

volatile uint16_t soil_raw_avg = 0;
volatile bool soil_data_ready = false;
static int dma_chan;
static uint16_t adc_buffer[ADC_SAMPLES];

static void dma_irq_handler(void) {
    dma_hw->ints0 = (1u << dma_chan);
    uint32_t suma = 0;
    for (int i = 0; i < ADC_SAMPLES; i++) suma += adc_buffer[i];
    soil_raw_avg = (uint16_t)(suma / ADC_SAMPLES);
    soil_data_ready = true;
    dma_channel_set_write_addr(dma_chan, adc_buffer, true);
}

static float get_distance_cm(void) {
    gpio_put(TRIG_PIN, 1); sleep_us(10); gpio_put(TRIG_PIN, 0);
    uint32_t t0 = time_us_32();
    while (!gpio_get(ECHO_PIN) && (time_us_32() - t0) < 20000);
    uint32_t echo_start = time_us_32();
    while (gpio_get(ECHO_PIN) && (time_us_32() - echo_start) < 20000);
    return (float)(time_us_32() - echo_start) * 0.0343f / 2.0f;
}

void setup_senzori(void) {
    gpio_init(TRIG_PIN); gpio_set_dir(TRIG_PIN, GPIO_OUT);
    gpio_init(ECHO_PIN); gpio_set_dir(ECHO_PIN, GPIO_IN);
    
    adc_init(); adc_gpio_init(SOIL_ADC_PIN); adc_select_input(0);
    adc_fifo_setup(true, true, 1, false, false);
    adc_set_clkdiv(480000.f);
    dma_chan = dma_claim_unused_channel(true);
    dma_channel_config cfg = dma_channel_get_default_config(dma_chan);
    channel_config_set_transfer_data_size(&cfg, DMA_SIZE_16);
    channel_config_set_read_increment(&cfg, false);
    channel_config_set_write_increment(&cfg, true);
    channel_config_set_dreq(&cfg, DREQ_ADC);
    dma_channel_configure(dma_chan, &cfg, adc_buffer, &adc_hw->fifo, ADC_SAMPLES, false);
    dma_channel_set_irq0_enabled(dma_chan, true);
    irq_set_exclusive_handler(DMA_IRQ_0, dma_irq_handler);
    irq_set_enabled(DMA_IRQ_0, true);
    adc_run(true);
    dma_channel_set_write_addr(dma_chan, adc_buffer, true);
}

void actualizeaza_senzori(int *dist, int *volum, uint16_t *sol_raw, bool *uscat, bool *err_sol_hardware, bool *err_sonic_hardware, bool *critic_gol, uint32_t timp) {
    static uint32_t ts_rezervor_devenit_gol = 0;
    
    float dist_f = get_distance_cm();
    *dist = (dist_f >= 0.0f && dist_f <= 9999.0f) ? (int)dist_f : 0;
    
    if (dist_f <= 0.0f || dist_f > INALTIME_REZERVOR_CM) {
        *volum = 0;
    } else {
        float inaltime_apa = INALTIME_REZERVOR_CM - dist_f;
        *volum = (int)(3.14159f * RAZA_REZERVOR_CM * RAZA_REZERVOR_CM * inaltime_apa);
        if (*volum < 0) *volum = 0;
    }

    if (dist_f <= 0.0f || dist_f > 400.0f) {
        *err_sonic_hardware = true;
        *critic_gol = false;
    } else {
        *err_sonic_hardware = false;
        bool citire_zice_gol = (dist_f >= PRAG_REZERVOR_MINIM_CM || *volum <= PRAG_VOLUM_MINIM_ML);
        if (citire_zice_gol) {
            if (ts_rezervor_devenit_gol == 0) ts_rezervor_devenit_gol = timp;
            else if (timp - ts_rezervor_devenit_gol >= 1500) *critic_gol = true;
        } else {
            ts_rezervor_devenit_gol = 0;
            *critic_gol = false;
        }
    }

    uint32_t irq_status = save_and_disable_interrupts();
    *sol_raw = soil_raw_avg;
    restore_interrupts(irq_status);

    if (*sol_raw < PRAG_ERR_SOL_CONECTAT) {
        *err_sol_hardware = true;
        *uscat = false;
    } else {
        *err_sol_hardware = false;
        *uscat = (*sol_raw > PRAG_SOL_USCAT);
    }
}