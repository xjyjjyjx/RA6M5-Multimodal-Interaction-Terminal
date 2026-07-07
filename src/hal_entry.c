#include "hal_data.h"
#include <string.h>
#include <stdbool.h>
#include <stdio.h>

/* ================= 引脚定义 ================= */

#define LED_PIN              BSP_IO_PORT_04_PIN_00

#define MOTOR_PIN            BSP_IO_PORT_02_PIN_05   // P205

#define YAW_PIN              BSP_IO_PORT_02_PIN_08   // P208，第一个舵机
#define PITCH_PIN            BSP_IO_PORT_02_PIN_10   // P210，第二个舵机

#define I2C_SCL_PIN          BSP_IO_PORT_01_PIN_12   // P112 -> MPU6050 SCL
#define I2C_SDA_PIN          BSP_IO_PORT_01_PIN_13   // P113 -> MPU6050 SDA

/* 四个铜箔触摸方块 */
#define TOUCH_CENTER_PIN     BSP_IO_PORT_01_PIN_09   // P109
#define TOUCH_AUTO_PIN       BSP_IO_PORT_01_PIN_10   // P110
#define TOUCH_TILT_PIN       BSP_IO_PORT_01_PIN_14   // P114
#define TOUCH_VIB_PIN        BSP_IO_PORT_01_PIN_15   // P115

/* ================= 舵机参数 ================= */

#define YAW_LEFT_US          1000
#define YAW_MID_US           1600
#define YAW_RIGHT_US         2200

#define PITCH_DOWN_US        1000
#define PITCH_MID_US         1500
#define PITCH_UP_US          2000

/* ================= MPU6050 参数 ================= */

#define MPU6050_ADDR         0x68
#define MPU6050_PWR_MGMT_1   0x6B
#define MPU6050_WHO_AM_I     0x75
#define MPU6050_ACCEL_XOUT_H 0x3B

#define TILT_THRESHOLD       7000

/* ================= 全局变量 ================= */

volatile bool g_uart_tx_done = false;
volatile bool g_cmd_ready = false;
volatile uint8_t g_cmd = 0;
volatile uint8_t g_rx_byte = 0;

/* ================= UART ================= */

void user_uart_callback(uart_callback_args_t *p_args)
{
    if (UART_EVENT_TX_COMPLETE == p_args->event)
    {
        g_uart_tx_done = true;
    }
    else if (UART_EVENT_RX_COMPLETE == p_args->event)
    {
        g_cmd = g_rx_byte;
        g_cmd_ready = true;

        R_SCI_UART_Read(&g_uart2_ctrl, (uint8_t *)&g_rx_byte, 1);
    }
    else if (UART_EVENT_RX_CHAR == p_args->event)
    {
        g_cmd = (uint8_t)p_args->data;
        g_cmd_ready = true;
    }
}

void uart_send_string(const char *str)
{
    g_uart_tx_done = false;
    R_SCI_UART_Write(&g_uart2_ctrl, (uint8_t *)str, strlen(str));

    while (!g_uart_tx_done)
    {
        ;
    }
}

/* ================= LED / Motor ================= */

void led_on(void)
{
    R_IOPORT_PinWrite(&g_ioport_ctrl, LED_PIN, BSP_IO_LEVEL_LOW);
}

void led_off(void)
{
    R_IOPORT_PinWrite(&g_ioport_ctrl, LED_PIN, BSP_IO_LEVEL_HIGH);
}

void motor_on(void)
{
    R_IOPORT_PinWrite(&g_ioport_ctrl, MOTOR_PIN, BSP_IO_LEVEL_HIGH);
}

void motor_off(void)
{
    R_IOPORT_PinWrite(&g_ioport_ctrl, MOTOR_PIN, BSP_IO_LEVEL_LOW);
}

void vibration_once(void)
{
    uart_send_string(">>> VIBRATION FEEDBACK ON\r\n");
    motor_on();
    R_BSP_SoftwareDelay(500, BSP_DELAY_UNITS_MILLISECONDS);
    motor_off();
    uart_send_string(">>> VIBRATION FEEDBACK OFF\r\n");
}

/* ================= 触摸按键 ================= */

void touch_pins_init(void)
{
    R_IOPORT_PinCfg(&g_ioport_ctrl, TOUCH_CENTER_PIN,
                    IOPORT_CFG_PORT_DIRECTION_INPUT | IOPORT_CFG_PULLUP_ENABLE);

    R_IOPORT_PinCfg(&g_ioport_ctrl, TOUCH_AUTO_PIN,
                    IOPORT_CFG_PORT_DIRECTION_INPUT | IOPORT_CFG_PULLUP_ENABLE);

    R_IOPORT_PinCfg(&g_ioport_ctrl, TOUCH_TILT_PIN,
                    IOPORT_CFG_PORT_DIRECTION_INPUT | IOPORT_CFG_PULLUP_ENABLE);

    R_IOPORT_PinCfg(&g_ioport_ctrl, TOUCH_VIB_PIN,
                    IOPORT_CFG_PORT_DIRECTION_INPUT | IOPORT_CFG_PULLUP_ENABLE);
}

bool touch_pressed(bsp_io_port_pin_t pin)
{
    bsp_io_level_t level;

    R_IOPORT_PinRead(&g_ioport_ctrl, pin, &level);

    if (level == BSP_IO_LEVEL_LOW)
    {
        R_BSP_SoftwareDelay(30, BSP_DELAY_UNITS_MILLISECONDS);

        R_IOPORT_PinRead(&g_ioport_ctrl, pin, &level);

        if (level == BSP_IO_LEVEL_LOW)
        {
            return true;
        }
    }

    return false;
}

void wait_touch_release(void)
{
    while (touch_pressed(TOUCH_CENTER_PIN) ||
           touch_pressed(TOUCH_AUTO_PIN) ||
           touch_pressed(TOUCH_TILT_PIN) ||
           touch_pressed(TOUCH_VIB_PIN))
    {
        R_BSP_SoftwareDelay(50, BSP_DELAY_UNITS_MILLISECONDS);
    }
}

/* ================= 软件 I2C ================= */

void i2c_delay(void)
{
    R_BSP_SoftwareDelay(5, BSP_DELAY_UNITS_MICROSECONDS);
}

void scl_release(void)
{
    R_IOPORT_PinCfg(&g_ioport_ctrl, I2C_SCL_PIN,
                    IOPORT_CFG_PORT_DIRECTION_INPUT | IOPORT_CFG_PULLUP_ENABLE);
}

void scl_low(void)
{
    R_IOPORT_PinCfg(&g_ioport_ctrl, I2C_SCL_PIN,
                    IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_PORT_OUTPUT_LOW);
}

void sda_release(void)
{
    R_IOPORT_PinCfg(&g_ioport_ctrl, I2C_SDA_PIN,
                    IOPORT_CFG_PORT_DIRECTION_INPUT | IOPORT_CFG_PULLUP_ENABLE);
}

void sda_low(void)
{
    R_IOPORT_PinCfg(&g_ioport_ctrl, I2C_SDA_PIN,
                    IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_PORT_OUTPUT_LOW);
}

bsp_io_level_t sda_read(void)
{
    bsp_io_level_t level;
    R_IOPORT_PinRead(&g_ioport_ctrl, I2C_SDA_PIN, &level);
    return level;
}

void soft_i2c_init(void)
{
    scl_release();
    sda_release();
    i2c_delay();
}

void soft_i2c_start(void)
{
    sda_release();
    scl_release();
    i2c_delay();

    sda_low();
    i2c_delay();

    scl_low();
    i2c_delay();
}

void soft_i2c_stop(void)
{
    sda_low();
    i2c_delay();

    scl_release();
    i2c_delay();

    sda_release();
    i2c_delay();
}

bool soft_i2c_write_byte(uint8_t data)
{
    for (int i = 0; i < 8; i++)
    {
        if (data & 0x80)
        {
            sda_release();
        }
        else
        {
            sda_low();
        }

        i2c_delay();

        scl_release();
        i2c_delay();

        scl_low();
        i2c_delay();

        data <<= 1;
    }

    sda_release();
    i2c_delay();

    scl_release();
    i2c_delay();

    bool ack = (sda_read() == BSP_IO_LEVEL_LOW);

    scl_low();
    i2c_delay();

    return ack;
}

uint8_t soft_i2c_read_byte(bool ack)
{
    uint8_t data = 0;

    sda_release();

    for (int i = 0; i < 8; i++)
    {
        data <<= 1;

        scl_release();
        i2c_delay();

        if (sda_read() == BSP_IO_LEVEL_HIGH)
        {
            data |= 0x01;
        }

        scl_low();
        i2c_delay();
    }

    if (ack)
    {
        sda_low();
    }
    else
    {
        sda_release();
    }

    i2c_delay();

    scl_release();
    i2c_delay();

    scl_low();
    i2c_delay();

    sda_release();

    return data;
}

/* ================= MPU6050 ================= */

bool mpu6050_write_reg(uint8_t reg, uint8_t data)
{
    soft_i2c_start();

    if (!soft_i2c_write_byte((MPU6050_ADDR << 1) | 0))
    {
        soft_i2c_stop();
        return false;
    }

    if (!soft_i2c_write_byte(reg))
    {
        soft_i2c_stop();
        return false;
    }

    if (!soft_i2c_write_byte(data))
    {
        soft_i2c_stop();
        return false;
    }

    soft_i2c_stop();

    return true;
}

bool mpu6050_read_regs(uint8_t reg, uint8_t *buf, uint32_t len)
{
    soft_i2c_start();

    if (!soft_i2c_write_byte((MPU6050_ADDR << 1) | 0))
    {
        soft_i2c_stop();
        return false;
    }

    if (!soft_i2c_write_byte(reg))
    {
        soft_i2c_stop();
        return false;
    }

    soft_i2c_start();

    if (!soft_i2c_write_byte((MPU6050_ADDR << 1) | 1))
    {
        soft_i2c_stop();
        return false;
    }

    for (uint32_t i = 0; i < len; i++)
    {
        if (i < len - 1)
        {
            buf[i] = soft_i2c_read_byte(true);
        }
        else
        {
            buf[i] = soft_i2c_read_byte(false);
        }
    }

    soft_i2c_stop();

    return true;
}

bool mpu6050_read_reg(uint8_t reg, uint8_t *data)
{
    return mpu6050_read_regs(reg, data, 1);
}

/* ================= 舵机控制 ================= */

void servo_write_two(uint32_t yaw_us, uint32_t pitch_us, uint32_t hold_ms)
{
    uint32_t cycles = hold_ms / 20;

    for (uint32_t i = 0; i < cycles; i++)
    {
        R_IOPORT_PinWrite(&g_ioport_ctrl, YAW_PIN, BSP_IO_LEVEL_HIGH);
        R_IOPORT_PinWrite(&g_ioport_ctrl, PITCH_PIN, BSP_IO_LEVEL_HIGH);

        if (yaw_us < pitch_us)
        {
            R_BSP_SoftwareDelay(yaw_us, BSP_DELAY_UNITS_MICROSECONDS);
            R_IOPORT_PinWrite(&g_ioport_ctrl, YAW_PIN, BSP_IO_LEVEL_LOW);

            R_BSP_SoftwareDelay(pitch_us - yaw_us, BSP_DELAY_UNITS_MICROSECONDS);
            R_IOPORT_PinWrite(&g_ioport_ctrl, PITCH_PIN, BSP_IO_LEVEL_LOW);

            R_BSP_SoftwareDelay(20000 - pitch_us, BSP_DELAY_UNITS_MICROSECONDS);
        }
        else if (pitch_us < yaw_us)
        {
            R_BSP_SoftwareDelay(pitch_us, BSP_DELAY_UNITS_MICROSECONDS);
            R_IOPORT_PinWrite(&g_ioport_ctrl, PITCH_PIN, BSP_IO_LEVEL_LOW);

            R_BSP_SoftwareDelay(yaw_us - pitch_us, BSP_DELAY_UNITS_MICROSECONDS);
            R_IOPORT_PinWrite(&g_ioport_ctrl, YAW_PIN, BSP_IO_LEVEL_LOW);

            R_BSP_SoftwareDelay(20000 - yaw_us, BSP_DELAY_UNITS_MICROSECONDS);
        }
        else
        {
            R_BSP_SoftwareDelay(yaw_us, BSP_DELAY_UNITS_MICROSECONDS);
            R_IOPORT_PinWrite(&g_ioport_ctrl, YAW_PIN, BSP_IO_LEVEL_LOW);
            R_IOPORT_PinWrite(&g_ioport_ctrl, PITCH_PIN, BSP_IO_LEVEL_LOW);

            R_BSP_SoftwareDelay(20000 - yaw_us, BSP_DELAY_UNITS_MICROSECONDS);
        }
    }
}

void demo_action(const char *msg, uint32_t yaw_us, uint32_t pitch_us, bool vibrate)
{
    uart_send_string(msg);
    led_on();

    if (vibrate)
    {
        vibration_once();
    }

    servo_write_two(yaw_us, pitch_us, 1000);

    led_off();
}

/* ================= 菜单 / 自动演示 ================= */

void print_menu(void)
{
    uart_send_string("\r\n========== Command Menu ==========\r\n");
    uart_send_string("0: Center Position\r\n");
    uart_send_string("1: Look Left Down\r\n");
    uart_send_string("2: Look Left Up\r\n");
    uart_send_string("3: Look Right Up\r\n");
    uart_send_string("4: Look Right Down\r\n");
    uart_send_string("5: Auto Demo Once\r\n");
    uart_send_string("m: Motor Vibration Test\r\n");
    uart_send_string("t: MPU6050 Tilt Control Mode\r\n");
    uart_send_string("q: Exit Tilt Mode\r\n");
    uart_send_string("----------------------------------\r\n");
    uart_send_string("Copper Touch Panel:\r\n");
    uart_send_string("CENTER: Center Position  -> P109\r\n");
    uart_send_string("AUTO  : Auto Demo Once   -> P110\r\n");
    uart_send_string("TILT  : Tilt Control     -> P114\r\n");
    uart_send_string("VIB   : Vibration Test   -> P115\r\n");
    uart_send_string("==================================\r\n");
    uart_send_string("Input command: ");
}

void auto_demo_once(void)
{
    demo_action("\r\nAuto 0: Center Position\r\n",
                YAW_MID_US, PITCH_MID_US, true);

    demo_action("Auto 1: Look Left Down\r\n",
                YAW_LEFT_US, PITCH_DOWN_US, false);

    demo_action("Auto 2: Look Left Up\r\n",
                YAW_LEFT_US, PITCH_UP_US, true);

    demo_action("Auto 3: Look Right Up\r\n",
                YAW_RIGHT_US, PITCH_UP_US, false);

    demo_action("Auto 4: Look Right Down\r\n",
                YAW_RIGHT_US, PITCH_DOWN_US, true);

    demo_action("Auto 5: Back To Center\r\n",
                YAW_MID_US, PITCH_MID_US, true);
}

/* ================= 倾斜控制 ================= */

int get_tilt_state(int16_t ax, int16_t ay)
{
    if (ax > TILT_THRESHOLD)
    {
        return 1;       // X+
    }
    else if (ax < -TILT_THRESHOLD)
    {
        return 2;       // X-
    }
    else if (ay > TILT_THRESHOLD)
    {
        return 3;       // Y+
    }
    else if (ay < -TILT_THRESHOLD)
    {
        return 4;       // Y-
    }
    else
    {
        return 0;       // Flat
    }
}

void control_by_state(int state, int16_t ax, int16_t ay, int16_t az)
{
    char text[160];

    uint32_t yaw_us = YAW_MID_US;
    uint32_t pitch_us = PITCH_MID_US;
    const char *action = "Flat -> Center";

    switch (state)
    {
        case 1:
            action = "X+ -> Yaw Right";
            yaw_us = YAW_RIGHT_US;
            pitch_us = PITCH_MID_US;
            break;

        case 2:
            action = "X- -> Yaw Left";
            yaw_us = YAW_LEFT_US;
            pitch_us = PITCH_MID_US;
            break;

        case 3:
            action = "Y+ -> Pitch Up";
            yaw_us = YAW_MID_US;
            pitch_us = PITCH_UP_US;
            break;

        case 4:
            action = "Y- -> Pitch Down";
            yaw_us = YAW_MID_US;
            pitch_us = PITCH_DOWN_US;
            break;

        default:
            action = "Flat -> Center";
            yaw_us = YAW_MID_US;
            pitch_us = PITCH_MID_US;
            break;
    }

    snprintf(text, sizeof(text),
             "ACC X=%6d, Y=%6d, Z=%6d  Action: %s\r\n",
             ax, ay, az, action);

    uart_send_string(text);

    led_on();
    servo_write_two(yaw_us, pitch_us, 300);
    led_off();
}

void tilt_control_mode(void)
{
    uint8_t accel_buf[6];

    int16_t ax;
    int16_t ay;
    int16_t az;

    int last_state = -1;
    int now_state = 0;

    uart_send_string("\r\nEnter MPU6050 Tilt Control Mode.\r\n");
    uart_send_string("Send q or touch CENTER to exit tilt mode.\r\n");

    while (1)
    {
        if (g_cmd_ready)
        {
            uint8_t cmd = g_cmd;
            g_cmd_ready = false;

            if (cmd == 'q' || cmd == 'Q')
            {
                uart_send_string("\r\nExit tilt mode by UART.\r\n");
                servo_write_two(YAW_MID_US, PITCH_MID_US, 800);
                return;
            }
        }

        if (touch_pressed(TOUCH_CENTER_PIN))
        {
            uart_send_string("\r\nExit tilt mode by CENTER touch.\r\n");
            vibration_once();
            servo_write_two(YAW_MID_US, PITCH_MID_US, 800);
            wait_touch_release();
            return;
        }

        if (mpu6050_read_regs(MPU6050_ACCEL_XOUT_H, accel_buf, 6))
        {
            ax = (int16_t)((accel_buf[0] << 8) | accel_buf[1]);
            ay = (int16_t)((accel_buf[2] << 8) | accel_buf[3]);
            az = (int16_t)((accel_buf[4] << 8) | accel_buf[5]);

            now_state = get_tilt_state(ax, ay);

            if (now_state != last_state)
            {
                vibration_once();
                last_state = now_state;
            }

            control_by_state(now_state, ax, ay, az);
        }
        else
        {
            uart_send_string("Read ACC failed.\r\n");
        }

        R_BSP_SoftwareDelay(100, BSP_DELAY_UNITS_MILLISECONDS);
    }
}

/* ================= 命令处理 ================= */

void process_command(uint8_t cmd)
{
    if (cmd == '\r' || cmd == '\n')
    {
        return;
    }

    uart_send_string("\r\n");

    switch (cmd)
    {
        case '0':
            demo_action("Command 0: Center Position\r\n",
                        YAW_MID_US, PITCH_MID_US, true);
            break;

        case '1':
            demo_action("Command 1: Look Left Down\r\n",
                        YAW_LEFT_US, PITCH_DOWN_US, false);
            break;

        case '2':
            demo_action("Command 2: Look Left Up\r\n",
                        YAW_LEFT_US, PITCH_UP_US, true);
            break;

        case '3':
            demo_action("Command 3: Look Right Up\r\n",
                        YAW_RIGHT_US, PITCH_UP_US, false);
            break;

        case '4':
            demo_action("Command 4: Look Right Down\r\n",
                        YAW_RIGHT_US, PITCH_DOWN_US, true);
            break;

        case '5':
            uart_send_string("Command 5: Auto Demo Once\r\n");
            auto_demo_once();
            break;

        case 'm':
        case 'M':
            uart_send_string("Command M: Motor Vibration Test\r\n");
            led_on();
            vibration_once();
            led_off();
            break;

        case 't':
        case 'T':
            uart_send_string("Command T: Tilt Control Mode\r\n");
            tilt_control_mode();
            break;

        default:
            uart_send_string("Unknown command.\r\n");
            break;
    }

    print_menu();
}

/* ================= 铜箔面板处理 ================= */

void process_touch_panel(void)
{
    if (touch_pressed(TOUCH_CENTER_PIN))
    {
        uart_send_string("\r\nTouch CENTER: Center Position\r\n");
        demo_action("Touch Action: Center Position\r\n",
                    YAW_MID_US, PITCH_MID_US, true);

        wait_touch_release();
        print_menu();
    }
    else if (touch_pressed(TOUCH_AUTO_PIN))
    {
        uart_send_string("\r\nTouch AUTO: Auto Demo Once\r\n");
        vibration_once();
        auto_demo_once();

        wait_touch_release();
        print_menu();
    }
    else if (touch_pressed(TOUCH_TILT_PIN))
    {
        uart_send_string("\r\nTouch TILT: Enter Tilt Control Mode\r\n");
        vibration_once();

        wait_touch_release();

        tilt_control_mode();

        print_menu();
    }
    else if (touch_pressed(TOUCH_VIB_PIN))
    {
        uart_send_string("\r\nTouch VIB: Motor Vibration Test\r\n");
        led_on();
        vibration_once();
        led_off();

        wait_touch_release();
        print_menu();
    }
}

/* ================= 主函数 ================= */

void hal_entry(void)
{
    char text[128];
    uint8_t who = 0;

    R_SCI_UART_Open(&g_uart2_ctrl, &g_uart2_cfg);
    R_SCI_UART_Read(&g_uart2_ctrl, (uint8_t *)&g_rx_byte, 1);

    R_IOPORT_PinCfg(&g_ioport_ctrl, LED_PIN,
                    IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_PORT_OUTPUT_HIGH);

    R_IOPORT_PinCfg(&g_ioport_ctrl, MOTOR_PIN,
                    IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_PORT_OUTPUT_LOW);

    R_IOPORT_PinCfg(&g_ioport_ctrl, YAW_PIN,
                    IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_PORT_OUTPUT_LOW);

    R_IOPORT_PinCfg(&g_ioport_ctrl, PITCH_PIN,
                    IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_PORT_OUTPUT_LOW);

    touch_pins_init();

    led_off();
    motor_off();

    soft_i2c_init();

    uart_send_string("\r\n============================\r\n");
    uart_send_string("RA6M5 Final Interaction Demo Plus\r\n");
    uart_send_string("UART + Auto Demo + MPU6050 + Copper Touch Panel\r\n");
    uart_send_string("P208: YAW Servo\r\n");
    uart_send_string("P210: PITCH Servo\r\n");
    uart_send_string("P205: Vibration Motor\r\n");
    uart_send_string("P112: MPU6050 SCL\r\n");
    uart_send_string("P113: MPU6050 SDA\r\n");
    uart_send_string("P109/P110/P114/P115: Copper Touch Panel\r\n");
    uart_send_string("============================\r\n");

    R_BSP_SoftwareDelay(500, BSP_DELAY_UNITS_MILLISECONDS);

    if (mpu6050_write_reg(MPU6050_PWR_MGMT_1, 0x00))
    {
        uart_send_string("MPU6050 wake up OK.\r\n");
    }
    else
    {
        uart_send_string("MPU6050 wake up failed.\r\n");
    }

    R_BSP_SoftwareDelay(100, BSP_DELAY_UNITS_MILLISECONDS);

    if (mpu6050_read_reg(MPU6050_WHO_AM_I, &who))
    {
        snprintf(text, sizeof(text), "WHO_AM_I = 0x%02X\r\n", who);
        uart_send_string(text);

        if (who == 0x68)
        {
            uart_send_string("MPU6050 detected OK.\r\n");
        }
        else
        {
            uart_send_string("I2C responded, but WHO_AM_I is not 0x68.\r\n");
        }
    }
    else
    {
        uart_send_string("Read WHO_AM_I failed.\r\n");
    }

    uart_send_string("System self test...\r\n");
    vibration_once();
    servo_write_two(YAW_MID_US, PITCH_MID_US, 800);
    uart_send_string("System ready.\r\n");

    print_menu();

    while (1)
    {
        if (g_cmd_ready)
        {
            uint8_t cmd = g_cmd;
            g_cmd_ready = false;
            process_command(cmd);
        }

        process_touch_panel();

        R_BSP_SoftwareDelay(20, BSP_DELAY_UNITS_MILLISECONDS);
    }
}
