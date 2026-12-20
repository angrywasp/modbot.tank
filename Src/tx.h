#include "simpletools.h"

#include "modules/MCU.h"
#include "modules/PSU.h"

#include "drivers/SSD1306.h"
#include "drivers/NRF24L01.h"
#include "IO.h"
#include "refs.h"

static byte *rf_addr = (byte *)"pbot";
static byte channel = 113;

#define OLED_SCL 2
#define OLED_SDA 3

#define SW1 23
#define SW2 24
#define SW3 25

#define LED1 27
#define LED2 0
#define LED3 1

#define ENC1_A 8
#define ENC1_B 9
#define ENC1_SW 10

#define ENC2_A 11
#define ENC2_B 12
#define ENC2_SW 13

#define ENC3_A 14
#define ENC3_B 15
#define ENC3_SW 16

#define BATTERY_PORT ad7812_A8

#define NRF_MOSI 18
#define NRF_MISO 21
#define NRF_CLK 20
#define NRF_CS 17
#define NRF_CE 19
#define NRF_PAYLOAD_SIZE 8
#define JOYSTICK_RANGE 105

mcu_context_t *mcu;
ssd1306_context_t *oled;
nrf_context_t *nrf;
psu_context_t * psu;

char print_out[32] = {0};

static void _display_text(ssd1306_context_t* oled, ushort y, char* str)
{
    int len = ssd1306_string_width(str, strlen(str));
    ssd1306_txt(oled, (oled->width - len) / 2, y, str); 
}

static nrf_context_t *_init_transmitter()
{
    nrf_context_t *tx = nrf_init(NRF_MOSI, NRF_MISO, NRF_CLK, NRF_CS, NRF_CE);
    /*nrf_set_primary_mode(tx, 0);
    nrf_enable_rx_pipes(tx, 0x00001);
    nrf_set_shockburst(tx, 1);
    nrf_set_payload_width(tx, 0, NRF_PAYLOAD_SIZE);
    nrf_set_transmitter_power(tx, 0);
    nrf_set_data_rate(tx, 0);
    nrf_set_rf_channel(tx, channel);
    nrf_write_rx_pipe_address(tx, 0, rf_addr);
    nrf_write_tx_pipe_address(tx, rf_addr);*/

    pause(1);

    byte a = nrf_set_primary_mode(tx, 0);
    byte b = nrf_enable_rx_pipes(tx, 0x00001);
    byte c = nrf_set_shockburst(tx, 1);
    byte d = nrf_set_payload_width(tx, 0, NRF_PAYLOAD_SIZE);
    byte e = nrf_set_transmitter_power(tx, 0);
    byte f = nrf_set_data_rate(tx, 0);
    byte g = nrf_set_rf_channel(tx, channel);
    byte h = nrf_write_rx_pipe_address(tx, 0, rf_addr);
    byte i = nrf_write_tx_pipe_address(tx, rf_addr);

    printf("TX Initialized: %02x%02x%02x%02x%02x%02x%02x%02x%02x\n", a, b, c, d, e, f, g, h, i);

    hi(tx->ce);
    pause(1);

    return tx;
}

void cog_io();
