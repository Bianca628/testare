#ifndef PUMP_FSM_H
#define PUMP_FSM_H

#include "config.h"

void setup_actuatori(void);
StarePompa ruleaza_fsm_pompa(bool sol_uscat, uint16_t soil_raw, bool eroare_critica, bool *err_timeout, uint32_t timp);
void actualizeaza_buzzer(bool eroare_critica, bool err_timeout, bool alarma_mute, uint32_t timp);

#endif