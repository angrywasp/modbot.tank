#include "simpletools.h"

#include "modules/MCU.h"
#include "modules/PSU.h"

#include "drivers/SSD1306.h"
#include "drivers/NRF24L01.h"
#include "IO.h"
#include "refs.h"

static byte *rf_addr = (byte *)"pbot";
static byte channel = 113;

#define BATTERY_PORT ad7812_A8

nrf_context_t *nrf;