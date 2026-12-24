#include "rx.h"

int main()
{
    pause(1000);
    byte *rx_dat = (byte *)malloc(NRF_PAYLOAD_SIZE);
    memset(rx_dat, 0x00, NRF_PAYLOAD_SIZE);

    nrf = _init_receiver();

    pause(1000);

    pwm_start(PWM_PERIOD_US);
    tank_track_t left_track, right_track;

    track_init(&left_track,  L1_IN, L2_IN, L_PWM, 0, true);
    track_init(&right_track, R1_IN, R2_IN, R_PWM, 1, false);

    int last_rx_tick = CNT;
    const int FAILSAFE_TICKS = CLKFREQ / 4; // 250 ms signal-loss timeout

    hi(L_STBY);
    hi(R_STBY);
    dir_out(L_STBY);
    dir_out(R_STBY);

    servo_angle(FPV_T_PWM,  900); // Center pan at 90.0 deg
    servo_angle(FPV_P_PWM, 900); // Center tilt at 90.0 deg

    while(true)
    {
        bool got_packet = false;

        //while (!nrf_fifo_status_rx_empty(nrf))
        for (int slot = 0; slot < 3 && !nrf_fifo_status_rx_empty(nrf); slot++)
        {
            nrf_receive(nrf, rx_dat, NRF_PAYLOAD_SIZE);
            got_packet = true;
        }

        if (got_packet)
        {
            last_rx_tick = CNT;

            sbyte lx = (sbyte)rx_dat[2], ly = (sbyte)rx_dat[3];
            sbyte rx = (sbyte)rx_dat[0], ry = (sbyte)rx_dat[1];
            int right_speed = 0, left_speed = 0;

            track_mix(lx, ly, &left_speed, &right_speed);

            track_set_speed(&left_track, left_speed);
            track_set_speed(&right_track, right_speed);

            int pan_deg10  = map_stick_to_servo(rx,  PAN_MIN,  PAN_MAX,  true);
            int tilt_deg10 = map_stick_to_servo(ry, TILT_MIN, TILT_MAX, true);

            servo_angle(FPV_P_PWM, pan_deg10);
            servo_angle(FPV_T_PWM, tilt_deg10);
        }
        else if ((CNT - last_rx_tick) > FAILSAFE_TICKS)
        {
            // No packet received for >250 ms: shut down motors safely
            track_set_speed(&left_track, 0);
            track_set_speed(&right_track, 0);
        }
    }
}

void track_init(tank_track_t *t, int in1, int in2, int pwm, int channel, bool invert)
{
    t->in1_pin = in1;
    t->in2_pin = in2;
    t->pwm_pin = pwm;
    t->pwm_channel = channel;
    t->invert = invert;

    low(in1);
    low(in2);
    low(pwm);
}

// x: -105 (full left) to +105 (full right)
// y: -105 (full reverse) to +105 (full forward)
// left_out, right_out: -105 to +105
void track_mix(signed char x, signed char y, int *left_out, int *right_out)
{
    int throttle = (int)y;
    int turn     = (int)x;

    // Optional: soften steering slightly (e.g., 80% turn authority) so the tank
    // isn't overly twitchy at high speeds. Change 80 to 100 for full 1:1 turn.
    turn = (turn * 80) / 100;

    int left  = throttle + turn;
    int right = throttle - turn;

    // Proportional scaling so combined stick inputs stay within ±105
    // without losing turn ratio at full forward + full turn
    int max_mag = abs(left);
    if (abs(right) > max_mag)
        max_mag = abs(right);

    if (max_mag > JOYSTICK_RANGE)
    {
        left  = (left * JOYSTICK_RANGE) / max_mag;
        right = (right * JOYSTICK_RANGE) / max_mag;
    }

    *left_out  = left;
    *right_out = right;
}

void track_set_speed(tank_track_t *t, int speed)
{
    if (t->invert)
        speed = -speed;

    if (speed > JOYSTICK_RANGE)  speed = JOYSTICK_RANGE;
    if (speed < -JOYSTICK_RANGE) speed = -JOYSTICK_RANGE;

    // Scale 0..JOYSTICK_RANGE to 0..PWM_PERIOD_US
    int duty = (abs(speed) * PWM_PERIOD_US) / JOYSTICK_RANGE;

    if (speed > 0)
    {
        low(t->in2_pin);
        high(t->in1_pin);
    }
    else if (speed < 0)
    {
        low(t->in1_pin);
        high(t->in2_pin);
    }
    else
    {
        low(t->in1_pin);
        low(t->in2_pin);
        duty = 0;
    }

    pwm_set(t->pwm_pin, t->pwm_channel, duty);
}

int map_stick_to_servo(signed char stick_val, int min_tenths, int max_tenths, bool invert)
{
    int val = (int)stick_val;
    if (invert)
        val = -val;

    if (val < -JOYSTICK_RANGE) val = -JOYSTICK_RANGE;
    if (val >  JOYSTICK_RANGE) val =  JOYSTICK_RANGE;

    // Shift -105..+105 into 0..210, then scale across (max_tenths - min_tenths)
    return min_tenths + ((val + JOYSTICK_RANGE) * (max_tenths - min_tenths)) / (2 * JOYSTICK_RANGE);
}
