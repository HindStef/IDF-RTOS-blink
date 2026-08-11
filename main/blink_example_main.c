/**
 @file blink_example_main.c 
 @brief Blink Example with freeRTOS Tasks.

 @todo Doxygen dokumenattion.
 
 @author Stefan Hinderegger - s.hinderegger@online.de
 
   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "led_strip.h"
#include "sdkconfig.h"

/* ************************************************************************* */
/*! FOREVER Makro für while Schleifen. */
#define FOREVER	1

/* ************************************************************************* */
static const char *TAG = "freeRTOS LED example";
QueueHandle_t LED_Queue;

/*! Use project configuration menu (idf.py menuconfig) to choose the GPIO to blink,
   or you can edit the following line and set a number here.
*/
#define BLINK_GPIO CONFIG_BLINK_GPIO

/* Prototypen */
void setup (void) ;
static void set_led (uint8_t u8_Led_state) ;
static void configure_led(void) ;
void timer_Task (void *pvParameters) ;
static void led_task(void *arg) ;

/* ************************************************************************* */
/* Funktionen */

#ifdef CONFIG_BLINK_LED_STRIP

static led_strip_handle_t led_strip;

/**
 @brief schaltet die onboard LED an oder aus.
 Die Farbe ist fest codiert.
 
*/
static void set_led (uint8_t u8_Led_state) {
    /* If the addressable LED is enabled */
    if (u8_Led_state) {
        /* Set the LED pixel using RGB from 0 (0%) to 255 (100%) for each color */
        /* led_strip_set_pixel(led_strip, 0, 0, 16, 0); */  /* LED grün*/
		/* led_strip_set_pixel(led_strip, 0, 20, 0, 0); */  /* LED rot */
		led_strip_set_pixel(led_strip, 0, 20, 20, 0); /* LED gelb  */
        /* Refresh the strip to send data */
        led_strip_refresh(led_strip);
    } else {
        /* Set all LED off to clear all pixels */
        led_strip_clear(led_strip);
    }
}

/**
 @brief konfiguriert die mehrfarbige Onboard LED.
*/
static void configure_led(void) {
    ESP_LOGI(TAG, "Example configured to blink addressable LED!");
    /* LED strip initialization with the GPIO and pixels number*/
    led_strip_config_t strip_config = {
        .strip_gpio_num = BLINK_GPIO,
        .max_leds = 1, // at least one LED on board
    };
	
#if CONFIG_BLINK_LED_STRIP_BACKEND_RMT
    led_strip_rmt_config_t rmt_config = {
        .resolution_hz = 10 * 1000 * 1000, // 10MHz
        .flags.with_dma = false,
    };
    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip));
	
#elif CONFIG_BLINK_LED_STRIP_BACKEND_SPI
    led_strip_spi_config_t spi_config = {
        .spi_bus = SPI2_HOST,
        .flags.with_dma = true,
    };
    ESP_ERROR_CHECK(led_strip_new_spi_device(&strip_config, &spi_config, &led_strip));
#else
	#error "unsupported LED strip backend"
#endif

    /* Set all LED off to clear all pixels */
    led_strip_clear(led_strip);
}

#elif CONFIG_BLINK_LED_GPIO
/**
 */
static void blink_led(void) {
    /* Set the GPIO level according to the state (LOW or HIGH)*/
    gpio_set_level(BLINK_GPIO, s_led_state);
}

/**
 */
static void configure_led(void) {
    ESP_LOGI(TAG, "Example configured to blink GPIO LED!");
    gpio_reset_pin(BLINK_GPIO);
    /* Set the GPIO as a push/pull output */
    gpio_set_direction(BLINK_GPIO, GPIO_MODE_OUTPUT);
}

#else
	#error "unsupported LED type"
#endif

/**
 @brief schickt jede Sekunde eine Nachricht an die led_task().
*/
void timer_Task (void *pvParameters) {
    int SentValue = 0;
	
    while (FOREVER) {
        SentValue++;
        printf("Sender Task: Sending value %d\n", SentValue);
        xQueueSend(LED_Queue, &SentValue, portMAX_DELAY);
		
   //   vTaskDelay(pdMS_TO_TICKS(1000)); // Send every second
		vTaskDelay(CONFIG_BLINK_PERIOD / portTICK_PERIOD_MS);
    }
}

/**
 @brief wartet auf eine Ereignis und schaltet dann die LED entsprechend.
 Wartet auf eine Nachricht in der LED_Queue. 
 Bit0 in receivedValue schaltet die LED an oder aus.
 
*/
static void led_task(void *arg) {
	static uint8_t s_led_state = 0;
	uint16_t receivedValue = 0;

	while (FOREVER) {
		
		if (xQueueReceive(LED_Queue, &receivedValue, portMAX_DELAY)) {
			s_led_state = receivedValue & 0x01U ; /* Mask Bit 0 */
			
			printf ("Receiver Task: Received value %d\n", receivedValue);
			ESP_LOGI (TAG, "%d Turning the LED %s!", receivedValue, s_led_state == true ? "ON" : "OFF");
			set_led (s_led_state);
			
			/* Toggle the LED state */
			/* s_led_state = !s_led_state; */
		}
    }
}

/**
 @brief ESP32-C6-DEVKIT1 einrichten.
 GPIO einrichten.

*/
void setup (void) {
	/* Configure the peripheral according to the LED type */
	configure_led();
}

/**
	@brief Hauptprogamm
*/
void app_main(void)
{
	setup();

	// Create a queue with space for 5 integer values
	LED_Queue= xQueueCreate(5, sizeof(uint16_t));
	
	if (LED_Queue== NULL) {
		printf("Failed to create LED queue\n");
		return;
	}

	xTaskCreate(timer_Task, "Sender Task", 2048, NULL,
				1, NULL) ;
   	xTaskCreate(led_task, "uart_rx_task", 1024 * 2, NULL,
	            configMAX_PRIORITIES - 1, NULL);

				
#if 0
	while (FOREVER) {
	}
#endif

}

/*   ***   EOF   ***   */
