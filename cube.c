#include <stdio.h> 
#include <stdlib.h>
#include <time.h>
#include "libopencm3/stm32/rcc.h"
#include "libopencm3/stm32/gpio.h"
#include "libopencm3/stm32/usart.h"
#include "libopencm3/stm32/adc.h"

#define TX_PIN GPIO6
#define RX_PIN GPIO7
#define LEDCUBE_PORT GPIOB
#define USART_PORT USART1

// Function to generate a new apple position
void generate_apple(int *apple_x, int *apple_y, int *apple_z, int snake[64][3], int snake_length, int cube[8][8][8]) {
    while (1) {
        
        // Generate a random position in the cube
        *apple_x = rand() % 8;
        *apple_y = rand() % 8;
        *apple_z = rand() % 8;

        // Check if the generated position is occupied by the snake
        int occupied = 0;
        for (int i = 0; i < snake_length; i++) {
            if (snake[i][0] == *apple_x && snake[i][1] == *apple_y && snake[i][2] == *apple_z) {
                occupied = 1;
                break;
            }
        }

        // If the position is not occupied, place the apple
        if (!occupied) {
            cube[*apple_x][*apple_y][*apple_z] = 1; // Mark apple in cube
            break;
        }
    }
}

int main() {
    // Seed random number generator
    srand(time(NULL));

    rcc_periph_clock_enable(RCC_GPIOB);
    rcc_periph_clock_enable(RCC_GPIOC);
    rcc_periph_clock_enable(RCC_USART1);
    rcc_periph_clock_enable(RCC_ADC12);

    adc_power_off(ADC1);
    adc_set_clk_prescale(ADC1, ADC_CCR_CKMODE_DIV1);
    adc_disable_external_trigger_regular(ADC1);
    adc_set_right_aligned(ADC1);
    adc_set_sample_time_on_all_channels(ADC1, ADC_SMPR_SMP_61DOT5CYC);
    adc_set_resolution(ADC1, ADC_CFGR1_RES_12_BIT);
    adc_power_on(ADC1);

    gpio_mode_setup(GPIOB, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO5);
    gpio_set_output_options(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_100MHZ, GPIO5);
    gpio_set(GPIOB, GPIO5);

    gpio_mode_setup(LEDCUBE_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, TX_PIN);
    gpio_set_af(LEDCUBE_PORT, GPIO_AF7, TX_PIN);
    gpio_mode_setup(LEDCUBE_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, RX_PIN);
    gpio_set_af(LEDCUBE_PORT, GPIO_AF7, RX_PIN);

    usart_set_baudrate(USART_PORT, 9600);
    usart_set_databits(USART_PORT, 8);
    usart_set_stopbits(USART_PORT, USART_STOPBITS_1);
    usart_set_mode(USART_PORT, USART_MODE_TX_RX);
    usart_set_parity(USART_PORT, USART_PARITY_NONE);
    usart_set_flow_control(USART_PORT, USART_FLOWCONTROL_NONE);
    usart_enable(USART_PORT);

    //Stores the state of each LED in the cube
	//0 is off and 1 is on
	int cube[8][8][8] = {0}; 
	
	//Stores the position of each part of the snake
    int snake[64][3];
    
    int snake_length = 3; //Initial snake length
    
    //Apple position
    int apple_x;
    int apple_y;
    int apple_z;

    // Initialise snake positions
    snake[0][0] = 4; snake[0][1] = 4; snake[0][2] = 4; // Head
    snake[1][0] = 3; snake[1][1] = 4; snake[1][2] = 4; // Body
    snake[2][0] = 2; snake[2][1] = 4; snake[2][2] = 4; // Tail

    // Turn on snake LEDs in the cube
    cube[snake[0][0]][snake[0][1]][snake[0][2]] = 1;
    cube[snake[1][0]][snake[1][1]][snake[1][2]] = 1;
    cube[snake[2][0]][snake[2][1]][snake[2][2]] = 1;

    // Generate initial apple
    generate_apple(&apple_x, &apple_y, &apple_z, snake, snake_length, cube);

	//If axis is 0, move snake along x-axis
	//If axis is 1, move snake along y-axis
	//If axis is 2, move snake along z-axis
	int axis = 1;

	//If forward is 1, move the snake in positive direction
	//If forward is -1, move the snake in negative direction
	int forward = 1;
	
	//Joystick values
	int joystickx = 0;
	int joysticky = 0;
	int joystickz = 0;

    while (1) {
        for (volatile unsigned int tmr = 5e5; tmr > 0; tmr--); //Delay

        //Read ADC channels
        uint8_t channelArray[] = {1};
        adc_set_regular_sequence(ADC1, 1, channelArray);
        adc_start_conversion_regular(ADC1);
        while (!(adc_eoc(ADC1)));
        joystickx = adc_read_regular(ADC1);

        channelArray[0] = 2;
        adc_set_regular_sequence(ADC1, 2, channelArray);
        adc_start_conversion_regular(ADC1);
        while (!(adc_eoc(ADC1)));
        joysticky = adc_read_regular(ADC1);

        channelArray[0] = 6;
        adc_set_regular_sequence(ADC1, 6, channelArray);
        adc_start_conversion_regular(ADC1);
        while (!(adc_eoc(ADC1)));
        joystickz = adc_read_regular(ADC1);

		//Update snake's direction
		if (joystickx > 2500) {
		    axis = 0;
		    forward = 1;
		}
		else if (joystickx < 1500) {
		    axis = 0;
		    forward = -1;
		}
		else if (joysticky > 2500) {
		    axis = 1;
		    forward = 1;
		}
		else if (joysticky < 1500) {
		    axis = 1;
		    forward = -1;
		}
		else if (joystickz > 2500) {
		    axis = 2;
		    forward = 1;
		}
		else if (joystickz < 1500) {
		    axis = 2;
		    forward = -1;
		}

        //Clear old snake position
        for (int i = 0; i < snake_length; i++) {
            cube[snake[i][0]][snake[i][1]][snake[i][2]] = 0;
        }

        // Move snake
        for (int i = snake_length - 1; i > 0; i--) {
            snake[i][0] = snake[i - 1][0];
            snake[i][1] = snake[i - 1][1];
            snake[i][2] = snake[i - 1][2];
        }
        snake[0][axis] += forward;
        
        // Wrap the snake if out of bounds
        if (snake[0][axis] < 0) 
            snake[0][axis] = 7;
        else if (snake[0][axis] > 7) 
            snake[0][axis] = 0;

        // Check if snake eats the apple
        if (snake[0][0] == apple_x && snake[0][1] == apple_y && snake[0][2] == apple_z) {
            snake_length++; // Increase snake length
            generate_apple(&apple_x, &apple_y, &apple_z, snake, snake_length, cube); // Generate new apple
        }

        //Update cube with new snake position
        for (int i = 0; i < snake_length; i++) {
            cube[snake[i][0]][snake[i][1]][snake[i][2]] = 1;
        }

        //Transmit cube data via USART
        usart_send_blocking(USART_PORT, 0xF2);
        
		int x;
		for (x = 0; x < 8; x++)
		{	
			int y;
			for (y = 0; y < 8; y++)
			{	
			    //Construct message using cube data
				int message = cube[x][y][0] + 2*cube[x][y][1] + 4*cube[x][y][2] +8*cube[x][y][3] +16*cube[x][y][4] +32*cube[x][y][5] +64*cube[x][y][6] +128*cube[x][y][7];
			    
				usart_send_blocking(USART_PORT, message);
			}
		}
    }
    return 0;
}

