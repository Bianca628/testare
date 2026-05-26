#ifndef SENSORS_H
#define SENSORS_H

#include "config.h"

void setup_senzori(void);
void actualizeaza_senzori(int *dist, int *volum, uint16_t *sol_raw, bool *uscat, bool *err_sol_hardware, bool *err_sonic_hardware, bool *critic_gol, uint32_t timp);

#endif