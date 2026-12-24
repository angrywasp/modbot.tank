#include "simpletools.h"
#include "servo.h"

#include "modules/MCU.h"
#include "modules/PSU.h"

#include "drivers/SSD1306.h"
#include "drivers/NRF24L01.h"
#include "IO.h"
#include "refs.h"

static byte *rf_addr = (byte *)"pbot";
static byte channel = 113;

#define BATTERY_PORT ad7812_A8

#define NRF_MOSI 3
#define NRF_MISO 27
#define NRF_CLK 0
#define NRF_CS 2
#define NRF_CE 1
#define NRF_PAYLOAD_SIZE 8

#define L1_IN 8
#define L2_IN 9
#define L_PWM 10
#define L_STBY 11

#define R1_IN 12
#define R2_IN 13
#define R_PWM 14
#define R_STBY 15

#define FPV_T_PWM 26
#define FPV_P_PWM 16

#define JOYSTICK_RANGE 105
#define PWM_PERIOD_US 50
#define PAN_MIN   0     // 0.0 deg
#define PAN_MAX   1800  // 180.0 deg
#define TILT_MIN  300   // 30.0 deg (prevents hitting tank hull)
#define TILT_MAX  1500  // 150.0 deg

typedef struct {
    volatile int in1_pin;
    volatile int in2_pin;
    volatile int pwm_pin;
    volatile int pwm_channel;   // 0 for Left track, 1 for Right track
    volatile bool invert;       // Set true if motor is mounted in reverse orientation
} tank_track_t;

nrf_context_t *nrf;

nrf_context_t *_init_receiver()
{

    nrf_context_t *rx = nrf_init(NRF_MOSI, NRF_MISO, NRF_CLK, NRF_CS, NRF_CE);

    pause(1);

    byte a = nrf_set_primary_mode(rx, 1);
    byte b = nrf_enable_rx_pipes(rx, 0x00001);
    byte c = nrf_set_shockburst(rx, 0);
    byte d = nrf_set_payload_width(rx, 0, NRF_PAYLOAD_SIZE);
    byte e = nrf_set_data_rate(rx, 0);
    byte f = nrf_set_rf_channel(rx, channel);
    byte g = nrf_write_rx_pipe_address(rx, 0, rf_addr);
    byte h = nrf_write_tx_pipe_address(rx, rf_addr);

    nrf_flush_rx(nrf);
    nrf_read_and_clear_interrupts(nrf);

    hi(rx->ce);

    printf("NRF Initialized: %02x%02x%02x%02x%02x%02x%02x%02x\n", a, b, c, d, e, f, g, h);

    pause(1);

    return rx;
}

long map(long x, long in_min, long in_max, long out_min, long out_max)
{
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

void track_init(tank_track_t *t, int in1, int in2, int pwm, int channel, bool invert);
void track_mix(signed char x, signed char y, int *left_out, int *right_out);
void track_set_speed(tank_track_t *t, int speed);
int map_stick_to_servo(signed char stick_val, int min_tenths, int max_tenths, bool invert);