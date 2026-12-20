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

#define NRF_MOSI 29
#define NRF_MISO 21
#define NRF_CLK 26
#define NRF_CS 28
#define NRF_CE 27
#define NRF_PAYLOAD_SIZE 8

nrf_context_t *nrf;

nrf_context_t *init_receiver()
{

    nrf_context_t *rx = nrf_init(NRF_MOSI, NRF_MISO, NRF_CLK, NRF_CS, NRF_CE);

    pause(1);

    byte a = nrf_set_primary_mode(rx, 1);
    byte b = nrf_enable_rx_pipes(rx, 0x00001);
    byte c = nrf_set_shockburst(rx, 1);
    byte d = nrf_set_payload_width(rx, 0, NRF_PAYLOAD_SIZE);
    byte f = nrf_set_data_rate(rx, 0);
    byte g = nrf_set_rf_channel(rx, channel);
    byte h = nrf_write_rx_pipe_address(rx, 0, rf_addr);
    byte i = nrf_write_tx_pipe_address(rx, rf_addr);

    printf("RX Initialized: %02x%02x%02x%02x%02x%02x%02x%02x\n", a, b, c, d, f, g, h, i);

    hi(rx->ce);
    pause(1);

    return rx;
}