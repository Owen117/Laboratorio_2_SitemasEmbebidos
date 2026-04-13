#include <stdbool.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h" 

#define VELOCIDAD_PLATAFORMA 5  
#define VELOCIDAD_PELOTA_INICIAL 30 
#define VELOCIDAD_PELOTA_MAXIMA  8  
#define INCREMENTO_VELOCIDAD     2  

void retardo_us(uint64_t microsegundos) {
    uint64_t inicio = esp_timer_get_time();
    while ((esp_timer_get_time() - inicio) < microsegundos) {}
}

const gpio_num_t todas_las_filas[6] = {
    GPIO_NUM_2, GPIO_NUM_4, GPIO_NUM_16, GPIO_NUM_15, GPIO_NUM_13, GPIO_NUM_12 
};
const gpio_num_t col_verdes[6] = {
    GPIO_NUM_23, GPIO_NUM_19, GPIO_NUM_5, GPIO_NUM_33, GPIO_NUM_25, GPIO_NUM_27
};
const gpio_num_t col_rojas[6] = {
    GPIO_NUM_22, GPIO_NUM_18, GPIO_NUM_17, GPIO_NUM_32, GPIO_NUM_26, GPIO_NUM_14
};

#define BTN_LEFT    GPIO_NUM_34
#define BTN_RIGHT   GPIO_NUM_35

uint8_t pantalla[6][6] = {0}; 

void app_main(void) {

    // SETUP
    for (int i = 0; i < 6; i++) {
        gpio_reset_pin(todas_las_filas[i]);
        gpio_set_direction(todas_las_filas[i], GPIO_MODE_OUTPUT);
        gpio_set_level(todas_las_filas[i], 0);
        
        gpio_reset_pin(col_verdes[i]);
        gpio_set_direction(col_verdes[i], GPIO_MODE_OUTPUT);
        gpio_set_level(col_verdes[i], 0);
        
        gpio_reset_pin(col_rojas[i]);
        gpio_set_direction(col_rojas[i], GPIO_MODE_OUTPUT);
        gpio_set_level(col_rojas[i], 0);
    }
    
    gpio_reset_pin(BTN_LEFT);
    gpio_set_direction(BTN_LEFT, GPIO_MODE_INPUT);
    gpio_reset_pin(BTN_RIGHT);
    gpio_set_direction(BTN_RIGHT, GPIO_MODE_INPUT);

    int posicion_x = 2; 
    int posicion_cpu = 2;

    int ultimo_btn_izq = 1, ultimo_btn_der = 1;
    
    int bola_x = posicion_x;      
    int bola_y = 4;      
    int bola_dx = 1;      
    int bola_dy = -1;    
    
    bool juego_iniciado = false; 
    int contador_frames = 0; 
    int velocidad_pelota_actual = VELOCIDAD_PELOTA_INICIAL; 

    int velocidad_cpu = VELOCIDAD_PLATAFORMA;

    while (1) {
        
        // ENTRADAS
        int e_der = gpio_get_level(BTN_RIGHT);
        int e_izq = gpio_get_level(BTN_LEFT);

        if (contador_frames % VELOCIDAD_PLATAFORMA == 0) {

            // JUGADOR
            if ((e_der == 0 && ultimo_btn_der == 1) || (e_izq == 0 && ultimo_btn_izq == 1)) {
                if (!juego_iniciado) {
                    juego_iniciado = true;
                    if (e_der == 0) bola_dx = 1;
                    if (e_izq == 0) bola_dx = -1;
                }
                
                if (e_der == 0 && posicion_x < 4) posicion_x++; 
                if (e_izq == 0 && posicion_x > 0) posicion_x--; 
            }

            ultimo_btn_izq = e_izq;
            ultimo_btn_der = e_der;
        }

        // CPU velocidad dinámica
        velocidad_cpu = velocidad_pelota_actual / 2;
        if (velocidad_cpu < 2) velocidad_cpu = 2;

        // Movimiento CPU
        if (contador_frames % velocidad_cpu == 0) {
            if (bola_x > posicion_cpu && posicion_cpu < 4) posicion_cpu++;
            else if (bola_x < posicion_cpu && posicion_cpu > 0) posicion_cpu--;
        }

        if (!juego_iniciado) {
            bola_x = posicion_x; 
            bola_y = 4;          
        }

        // FISICAS
        if (juego_iniciado && (contador_frames % velocidad_pelota_actual == 0)) {
            
            // HORIZONTAL
            bola_x += bola_dx;
            if (bola_x < 0) { bola_x = 1; bola_dx = 1; }
            else if (bola_x > 5) { bola_x = 4; bola_dx = -1; }

            // VERTICAL
            bola_y += bola_dy;

            // CPU (ARRIBA)
            if (bola_y <= 0) {
                if (bola_x == posicion_cpu || bola_x == posicion_cpu + 1) {
                    
                    bola_y = 1;
                    bola_dy = 1;

                    if (bola_x == posicion_cpu) bola_dx = -1;
                    else bola_dx = 1;

                } else {

                    // 🟢 GANASTE
                    for (int f = 0; f < 85; f++) {
                        for (int r = 0; r < 6; r++) {

                            for (int i = 0; i < 6; i++) {
                                gpio_set_level(todas_las_filas[i], 0);
                                gpio_set_level(col_verdes[i], 0);
                                gpio_set_level(col_rojas[i], 0);
                            }

                            for (int c = 0; c < 6; c++) {
                                gpio_set_level(col_verdes[c], 1);
                            }

                            gpio_set_level(todas_las_filas[r], 1);
                            retardo_us(2000);

                            gpio_set_level(todas_las_filas[r], 0);
                            for (int c = 0; c < 6; c++) {
                                gpio_set_level(col_verdes[c], 0);
                            }
                        }
                    }

                    posicion_x = 2;
                    posicion_cpu = 2;
                    bola_x = posicion_x;
                    bola_y = 4;
                    bola_dx = 1;
                    bola_dy = -1;
                    juego_iniciado = false;
                    velocidad_pelota_actual = VELOCIDAD_PELOTA_INICIAL;
                }
            }

            // JUGADOR (ABAJO)
            else if (bola_y == 5) {
                if (bola_x == posicion_x || bola_x == posicion_x + 1) {
                    
                    bola_y = 4;
                    bola_dy = -1;

                    if (bola_x == posicion_x) bola_dx = -1;
                    else bola_dx = 1;

                    if (velocidad_pelota_actual > VELOCIDAD_PELOTA_MAXIMA) {
                        velocidad_pelota_actual -= INCREMENTO_VELOCIDAD;
                    }

                } else {

                    // 🔴 PERDISTE
                    for (int f = 0; f < 85; f++) {
                        for (int r = 0; r < 6; r++) {

                            for (int i = 0; i < 6; i++) {
                                gpio_set_level(todas_las_filas[i], 0);
                                gpio_set_level(col_verdes[i], 0);
                                gpio_set_level(col_rojas[i], 0);
                            }

                            for (int c = 0; c < 6; c++) {
                                gpio_set_level(col_rojas[c], 1);
                            }

                            gpio_set_level(todas_las_filas[r], 1);
                            retardo_us(2000);

                            gpio_set_level(todas_las_filas[r], 0);
                            for (int c = 0; c < 6; c++) {
                                gpio_set_level(col_rojas[c], 0);
                            }
                        }
                    }

                    posicion_x = 2;
                    posicion_cpu = 2;
                    bola_x = posicion_x;
                    bola_y = 4;
                    bola_dy = -1;
                    juego_iniciado = false;
                    velocidad_pelota_actual = VELOCIDAD_PELOTA_INICIAL;
                }
            }
        }

        // PANTALLA
        for(int r=0; r<6; r++) {
            for(int c=0; c<6; c++) {
                pantalla[r][c] = 0;
            }
        }
        
        pantalla[bola_y][bola_x] = 2;      

        pantalla[5][posicion_x] = 1;       
        pantalla[5][posicion_x + 1] = 1;  

        pantalla[0][posicion_cpu] = 1;
        pantalla[0][posicion_cpu + 1] = 1;

        // MULTIPLEXADO
        for (int r = 0; r < 6; r++) {
            for (int i = 0; i < 6; i++) {
                gpio_set_level(todas_las_filas[i], 0);
                gpio_set_level(col_verdes[i], 0);
                gpio_set_level(col_rojas[i], 0); 
            }
            
            for (int c = 0; c < 6; c++) {
                if (pantalla[r][c] == 1) gpio_set_level(col_verdes[c], 1); 
                else if (pantalla[r][c] == 2) gpio_set_level(col_rojas[c], 1);  
            }
            
            gpio_set_level(todas_las_filas[r], 1);
            retardo_us(2000); 
            gpio_set_level(todas_las_filas[r], 0); 
        }

        contador_frames++;
        vTaskDelay(pdMS_TO_TICKS(1)); 
    }
}