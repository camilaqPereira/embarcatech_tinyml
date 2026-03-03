#include <stdio.h>
#include "pico/stdlib.h"
#include <math.h>

#include "tflm_wrapper.h"
#include "ssd1306.h"

#define IMG_WIDTH  14
#define IMG_HEIGHT 14
#define IMG_SIZE   (IMG_WIDTH * IMG_HEIGHT)

 #define BLUE_LED_PIN 12

static void draw_string(ssd1306_t *ssd, const char *str, uint8_t x, uint8_t y) {
    ssd1306_fill(ssd, false); // Clear the display
    ssd1306_draw_string(ssd, str, x, y);
    ssd1306_send_data(ssd);
}


static int argmax_i8(const int8_t* v, int n) {
    int best = 0;
    int8_t bestv = v[0];
    for (int i = 1; i < n; i++) {
        if (v[i] > bestv) { bestv = v[i]; best = i; }
    }
    return best;
}

// Função auxiliar: quantiza float para int8 com scale e zero_point
static int8_t quantize_f32_to_i8(float x, float scale, int zp) {
    // q = round(x/scale) + zp
    long q = lroundf(x / scale) + zp;
    if (q < -128) q = -128;
    if (q >  127) q = 127;
    return (int8_t)q;
}

int main()
{
    // ------------  Inicialização padrão do Pico -------------
    stdio_init_all();
    sleep_ms(1000);

    //Configuração do LED azul
    gpio_init(BLUE_LED_PIN);
    gpio_set_dir(BLUE_LED_PIN, GPIO_OUT);
    gpio_put(BLUE_LED_PIN, 0); // Acende o LED azul para indicar funcionamento

    // ------------ Inicialização do I2C para o display -------------
    ssd1306_t ssd;

    i2c_init(I2C_PORT_SSD1306, 400*1000); // Initialize I2C at 400kHz
    gpio_set_function(I2C_SDA_SSD1306, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_SSD1306, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_SSD1306);
    gpio_pull_up(I2C_SCL_SSD1306);
    
    ssd1306_init(&ssd, DISPLAY_WIDTH, DISPLAY_HEIGHT, false, DISPLAY_ADDRESS, I2C_PORT_SSD1306);
    ssd1306_config(&ssd);
    ssd1306_send_data(&ssd);




    // ------------- Inicialização do TFLM -------------
    int rc = tflm_init();
    if (rc != 0) {
        printf("tflm_init falhou: %d\n", rc);
        while (1) tight_loop_contents();
    }

    // ------------- Preparação do input e execução do modelo -------------
    
    // Obtendo ponteiro do tensor de entrada
    int in_bytes = 0;
    int8_t* in = tflm_input_ptr(&in_bytes);

    // Obtendo ponteiro do tensor de saída
    int out_bytes = 0;
    int8_t* out = tflm_output_ptr(&out_bytes);

    // Verificação de ponteiros nulos
    if (!in || !out) {
        printf("Erro: ponteiro input/output nulo\n");
        while (1) tight_loop_contents();
    }

    // Obter parâmetros de quantização
    float in_scale = tflm_input_scale();
    int   in_zp    = tflm_input_zero_point();

    // Parâmetros de saída
    float out_scale = tflm_output_scale();
    int   out_zp    = tflm_output_zero_point();

    if (in_bytes < IMG_SIZE) {
        printf("Erro: input menor que %d bytes\n", IMG_SIZE);
        while (1) tight_loop_contents();
    }

    
    uint8_t usb_buffer[IMG_SIZE];
    
    while (true) {

        ssd1306_fill(&ssd, false); // Clear the display
        ssd1306_rect(&ssd, 3, 3, 122, 60, true, false);
        ssd1306_draw_string(&ssd, "TINYML CNN", 5, 5);
        ssd1306_hline(&ssd, 3, 125, 15, true);

        ssd1306_draw_string(&ssd, "Aguardando", 20, 25);
        ssd1306_draw_string(&ssd, "imagem via", 20, 35);
        ssd1306_draw_string(&ssd, "USB...", 20, 45);

        ssd1306_send_data(&ssd);

        gpio_put(BLUE_LED_PIN, 1); // Acende o LED azul indicando espera por imagem

        if(stdio_usb_connected()){
            
            // ------------- Ler imagem via USB -------------

            for (size_t i = 0; i < IMG_SIZE; i++)
            {
                int c = getchar();
                
                if(i == 0){
                    // Indicador visual de recepção via USB
                    gpio_put(BLUE_LED_PIN, 0); 
                }
                
                if (c == EOF) {
                    draw_string(&ssd, "Erro na leitura USB", 10, 40);
                    sleep_ms(3000);
                    break;
                }

                usb_buffer[i] = (uint8_t)c;
            }

            // ------------- Pré-processar e executar o modelo -------------
            
            // Normalizar e quantizar a imagem recebida
            for (int i = 0; i < IMG_WIDTH * IMG_HEIGHT; i++) {
                float x = (float)usb_buffer[i] / 255.0f;
                in[i] = quantize_f32_to_i8(x, in_scale, in_zp);
            }

            // Realizar inferência
            rc = tflm_invoke();
            if (rc != 0) {
                draw_string(&ssd, "Inferencia falhou", 10, 40);
                sleep_ms(3000);
                continue;
            }

            // Obter predição
            int pred = argmax_i8(out, 10);

            // Mostrar resultado no display
            char msg[30];
            snprintf(msg, sizeof(msg), "Predicao: %d", pred);
            ssd1306_fill(&ssd, false); // Clear the display
            ssd1306_rect(&ssd, 3, 3, 122, 60, true, false);
            ssd1306_draw_string(&ssd, "TINYML CNN", 5, 5);
            ssd1306_hline(&ssd, 3, 125, 15, true);
            ssd1306_draw_string(&ssd, msg, 20, 30);
            ssd1306_draw_string(&ssd, "Acertei??", 20, 45);
            ssd1306_send_data(&ssd);
            sleep_ms(5000);  

        }
    }
}
