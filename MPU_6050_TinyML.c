#include <stdio.h>
#include <math.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/gpio.h"
#include "tflm_wrapper.h"
#include "mpu_normalization.h"

// ================= MPU6050 =================
#define MPU_ADDR 0x68
#define REG_PWR_MGMT_1 0x6B
#define REG_ACCEL_XOUT_H 0x3B

#define I2C_PORT i2c0
#define PIN_SDA 0
#define PIN_SCL 1

#define PIN_RED 14
#define PIN_GREEN 15
#define PIN_BLUE 26

#define N 10
static int ax_buf[N] = {0};
static int ay_buf[N] = {0};
static int az_buf[N] = {0};
static int buf_idx = 0;

void mpu6050_init()
{
    uint8_t buf[] = {REG_PWR_MGMT_1, 0x00};
    i2c_write_blocking(I2C_PORT, MPU_ADDR, buf, 2, false);
}

// Função para ler os dados brutos de aceleração
void mpu6050_read_accel(int16_t accel[3])
{
    uint8_t buffer[6];
    uint8_t val = REG_ACCEL_XOUT_H;

    // Envia o endereço do registrador inicial
    i2c_write_blocking(I2C_PORT, MPU_ADDR, &val, 1, true);
    // Lê 6 bytes (X_H, X_L, Y_H, Y_L, Z_H, Z_L)
    i2c_read_blocking(I2C_PORT, MPU_ADDR, buffer, 6, false);

    // Combina os bytes High e Low em inteiros de 16 bits
    accel[0] = (buffer[0] << 8) | buffer[1]; // Eixo X
    accel[1] = (buffer[2] << 8) | buffer[3]; // Eixo Y
    accel[2] = (buffer[4] << 8) | buffer[5]; // Eixo Z
}

// ================= TFLM helpers =================
static int argmax_i8(const int8_t *v, int n)
{
    int best = 0;
    int8_t bestv = v[0];
    for (int i = 1; i < n; i++)
    {
        if (v[i] > bestv)
        {
            bestv = v[i];
            best = i;
        }
    }
    return best;
}

static int8_t quantize_f32_to_i8(float x, float scale, int zp)
{
    long q = lroundf(x / scale) + zp;
    if (q < -128)
        q = -128;
    if (q > 127)
        q = 127;
    return (int8_t)q;
}

// ================= MAIN =================
int main()
{
    stdio_init_all();
    sleep_ms(3000);

    printf("Inicializando I2C...\n");

    gpio_init(PIN_RED);
    gpio_set_dir(PIN_RED, GPIO_OUT);
    gpio_put(PIN_RED, 0);

    gpio_init(PIN_BLUE);
    gpio_set_dir(PIN_BLUE, GPIO_OUT);
    gpio_put(PIN_BLUE, 0);

    gpio_init(PIN_GREEN);
    gpio_set_dir(PIN_GREEN, GPIO_OUT);
    gpio_put(PIN_BLUE, 0);

    printf("LEDs inicializados\n");

    // Inicialização do I2C a 400kHz
    i2c_init(I2C_PORT, 400 * 1000);
    gpio_set_function(PIN_SDA, GPIO_FUNC_I2C);
    gpio_set_function(PIN_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(PIN_SDA);
    gpio_pull_up(PIN_SCL);

    mpu6050_init();
    printf("MPU6050 OK\n");

    // -------- Inicializa TFLM --------
    if (tflm_init() != 0)
    {
        printf("Erro TFLM\n");
        while (1)
            ;
    }

    int in_bytes, out_bytes;
    int8_t *in = tflm_input_ptr(&in_bytes);
    int8_t *out = tflm_output_ptr(&out_bytes);

    float in_scale = tflm_input_scale();
    int in_zp = tflm_input_zero_point();

    float out_scale = tflm_output_scale();
    int out_zp = tflm_output_zero_point();

    // printf("INPUT scale=%f zp=%d\n", in_scale, in_zp);
    // printf("OUTPUT scale=%f zp=%d\n", out_scale, out_zp);

    printf("Modelo pronto\n");

    int16_t accel[3];

    while (1)
    {
        mpu6050_read_accel(accel);

        // ========= PRÉ-PROCESSAMENTO =========
        int ax = accel[0];
        int ay = accel[1];
        int az = accel[2];

        // ===== MÉDIA MÓVEL =====
        ax_buf[buf_idx] = ax;
        ay_buf[buf_idx] = ay;
        az_buf[buf_idx] = az;

        buf_idx = (buf_idx + 1) % N;

        int ax_sum = 0, ay_sum = 0, az_sum = 0;
        for (int i = 0; i < N; i++)
        {
            ax_sum += ax_buf[i];
            ay_sum += ay_buf[i];
            az_sum += az_buf[i];
        }

        ax = ax_sum / N;
        ay = ay_sum / N;
        az = az_sum / N;

        // printf("AX=%d AY=%d AZ=%d\n",ax, ay, az);

        // ===== NORMALIZAÇÃO (igual ao treino) =====
        float ax_n = (ax - mpu_means[0]) / mpu_stds[0];
        float ay_n = (ay - mpu_means[1]) / mpu_stds[1];
        float az_n = (az - mpu_means[2]) / mpu_stds[2];

        // printf("norm: %.2f %.2f %.2f\n", ax_n, ay_n, az_n);

        in[0] = quantize_f32_to_i8(ax_n, in_scale, in_zp);
        in[1] = quantize_f32_to_i8(ay_n, in_scale, in_zp);
        in[2] = quantize_f32_to_i8(az_n, in_scale, in_zp);

        // printf("q: %d %d %d\n", in[0], in[1], in[2]);

        // ========= INFERÊNCIA =========
        if (tflm_invoke() != 0)
        {
            printf("Erro inferência\n");
            continue;
        }

        int pred = argmax_i8(out, 3);

        gpio_put(PIN_RED, 0);
        gpio_put(PIN_GREEN, 0);
        gpio_put(PIN_BLUE, 0);

        if (pred == 0)
        {
            gpio_put(PIN_BLUE, 1);
            printf("AX=%d AY=%d AZ=%d -> Classe = %d -> Repouso\n", ax, ay, az, pred);
        }
        else if (pred == 1)
        {
            gpio_put(PIN_GREEN, 1);
            printf("AX=%d AY=%d AZ=%d -> Classe = %d -> Trabalhando Normal\n", ax, ay, az, pred);
        }
        else
        {
            gpio_put(PIN_RED, 1);
            printf("AX=%d AY=%d AZ=%d -> Classe = %d -> Trabalho anômalo\n", ax, ay, az, pred);
        }

        sleep_ms(200);
    }
}