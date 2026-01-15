#include "tft.h"
#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/spi/spidev.h>
#include <string.h>
#define GPIOD_API_VERSION 2
#include <gpiod.h>

/* ---------------- GPIO numbers (BCM) ---------------- */

#define DC_PIN   25
#define RST_PIN  24
#define GPIO_CHIP_NAME "/dev/gpiochip0"

static struct gpiod_chip *gpio_chip = NULL;
static struct gpiod_line *dc_line = NULL;
static struct gpiod_line *rst_line = NULL;

int spi_fd;

/* ---------------- FONT 5x7 (ASCII 32 to 47 only) ---------------- */
static const uint8_t font5x7[][5] =
{
    {0x00,0x00,0x00,0x00,0x00}, // space
    {0x00,0x00,0x5F,0x00,0x00}, // !
    {0x00,0x07,0x00,0x07,0x00}, // "
    {0x14,0x7F,0x14,0x7F,0x14}, // #
    {0x24,0x2A,0x7F,0x2A,0x12}, // $
    {0x23,0x13,0x08,0x64,0x62}, // %
    {0x36,0x49,0x55,0x22,0x50}, // &
    {0x00,0x05,0x03,0x00,0x00}, // '
    {0x00,0x1C,0x22,0x41,0x00}, // (
    {0x00,0x41,0x22,0x1C,0x00}, // )
    {0x14,0x08,0x3E,0x08,0x14}, // *
    {0x08,0x08,0x3E,0x08,0x08}, // +
    {0x00,0x50,0x30,0x00,0x00}, // ,
    {0x08,0x08,0x08,0x08,0x08}, // -
    {0x00,0x60,0x60,0x00,0x00}, // .
    {0x20,0x10,0x08,0x04,0x02}, // /
};

/* ---------------- GPIO libgpiod ---------------- */
static int gpio_init(void)
{
    gpio_chip = gpiod_chip_open(GPIO_CHIP_NAME);
    if (!gpio_chip) {
        printf("[ERROR] gpio_init: cannot open GPIO chip %s\n", GPIO_CHIP_NAME);
        return -1;
    }
    dc_line = gpiod_chip_get_line(gpio_chip, DC_PIN);
    rst_line = gpiod_chip_get_line(gpio_chip, RST_PIN);
    if (!dc_line || !rst_line) {
        printf("[ERROR] gpio_init: cannot get GPIO lines\n");
        return -1;
    }
    if (gpiod_line_request_output(dc_line, "tft_dc", 0) < 0) {
        printf("[ERROR] gpio_init: cannot request DC line as output\n");
        return -1;
    }
    if (gpiod_line_request_output(rst_line, "tft_rst", 1) < 0) {
        printf("[ERROR] gpio_init: cannot request RST line as output\n");
        return -1;
    }
    return 0;
}

static void gpio_write(int pin, int v)
{
    struct gpiod_line *line = NULL;
    if (pin == DC_PIN) line = dc_line;
    else if (pin == RST_PIN) line = rst_line;
    else {
        printf("[ERROR] gpio_write: unknown pin %d\n", pin);
        return;
    }
    if (gpiod_line_set_value(line, v) < 0) {
        printf("[ERROR] gpio_write: failed to set value for pin %d\n", pin);
    }
}

static void gpio_cleanup(void)
{
    if (dc_line) gpiod_line_release(dc_line);
    if (rst_line) gpiod_line_release(rst_line);
    if (gpio_chip) gpiod_chip_close(gpio_chip);
}

/* ---------------- SPI ---------------- */
static void spi_init(void)
{
    uint8_t mode = 0;
    uint32_t speed = 8000000;

    spi_fd = open("/dev/spidev0.0",O_RDWR);
    if(spi_fd < 0) {
        printf("[ERROR] spi_init: cannot open SPI device /dev/spidev0.0\n");
        return;
    }
    if(ioctl(spi_fd,SPI_IOC_WR_MODE,&mode) < 0) {
        printf("[ERROR] spi_init: cannot set SPI mode\n");
    }
    if(ioctl(spi_fd,SPI_IOC_WR_MAX_SPEED_HZ,&speed) < 0) {
        printf("[ERROR] spi_init: cannot set SPI speed\n");
    }
}

static void spi_write(uint8_t *d,int l)
{
    int ret = write(spi_fd,d,l);
    if(ret < 0) {
        printf("[ERROR] spi_write: failed to write SPI data\n");
    }
}

/* ---------------- TFT low level ---------------- */
static void tft_cmd(uint8_t c)
{
    printf("[DEBUG] tft_cmd: Sending command 0x%02X\n", c);
    gpio_write(DC_PIN,0);
    spi_write(&c,1);
}

static void tft_data(uint8_t d)
{
    printf("[DEBUG] tft_data: Sending data 0x%02X\n", d);
    gpio_write(DC_PIN,1);
    spi_write(&d,1);
}

/* ---------------- TFT reset ---------------- */
static void tft_reset(void)
{
    printf("[DEBUG] tft_reset: Resetting display\n");
    gpio_write(RST_PIN,0);
    usleep(100000);
    gpio_write(RST_PIN,1);
    usleep(100000);
}

/* ---------------- TFT init ---------------- */
void tft_init(void)
{
    printf("[DEBUG] tft_init: Starting display initialization\n");

    if (gpio_init() < 0) {
        printf("[ERROR] tft_init: GPIO initialization failed\n");
        return;
    }
    // ...existing code...
    printf("[DEBUG] tft_init: Initialization complete\n");
    // Clean up GPIO on exit (optional, or call at program end)
    // gpio_cleanup();

    spi_init();
    tft_reset();

    printf("[DEBUG] tft_init: Sending ST7735 initialization sequence\n");
    tft_cmd(0x01); // Software reset
    usleep(150000);

    tft_cmd(0x11); // Sleep out
    usleep(150000);

    tft_cmd(0xB1); // Frame rate control (normal mode)
    tft_data(0x01);
    tft_data(0x2C);
    tft_data(0x2D);

    tft_cmd(0xB2); // Frame rate control (idle mode)
    tft_data(0x01);
    tft_data(0x2C);
    tft_data(0x2D);

    tft_cmd(0xB3); // Frame rate control (partial mode)
    tft_data(0x01);
    tft_data(0x2C);
    tft_data(0x2D);
    tft_data(0x01);
    tft_data(0x2C);
    tft_data(0x2D);

    tft_cmd(0xB4); // Display inversion control
    tft_data(0x07);

    tft_cmd(0xC0); // Power control 1
    tft_data(0xA2);
    tft_data(0x02);
    tft_data(0x84);

    tft_cmd(0xC1); // Power control 2
    tft_data(0xC5);

    tft_cmd(0xC2); // Power control 3
    tft_data(0x0A);
    tft_data(0x00);

    tft_cmd(0xC3); // Power control 4
    tft_data(0x8A);
    tft_data(0x2A);

    tft_cmd(0xC4); // Power control 5
    tft_data(0x8A);
    tft_data(0xEE);

    tft_cmd(0xC5); // VCOM control 1
    tft_data(0x0E);

    tft_cmd(0x36); // Memory data access control
    tft_data(0xC8); // MX, MY, RGB mode

    tft_cmd(0x3A); // Interface pixel format
    tft_data(0x05); // 16-bit/pixel

    tft_cmd(0xE0); // Gamma correction (+)
    tft_data(0x02); tft_data(0x1C); tft_data(0x07); tft_data(0x12);
    tft_data(0x37); tft_data(0x32); tft_data(0x29); tft_data(0x2D);
    tft_data(0x29); tft_data(0x25); tft_data(0x2B); tft_data(0x39);
    tft_data(0x00); tft_data(0x01); tft_data(0x03); tft_data(0x10);

    tft_cmd(0xE1); // Gamma correction (-)
    tft_data(0x03); tft_data(0x1D); tft_data(0x07); tft_data(0x06);
    tft_data(0x2E); tft_data(0x2C); tft_data(0x29); tft_data(0x2D);
    tft_data(0x2E); tft_data(0x2E); tft_data(0x37); tft_data(0x3F);
    tft_data(0x00); tft_data(0x00); tft_data(0x02); tft_data(0x10);

    tft_cmd(0x13); // Normal display mode on
    usleep(10000);

    tft_cmd(0x29); // Display on
    usleep(100000);
    printf("[DEBUG] tft_init: Initialization complete\n");
}

/* ---------------- Drawing ---------------- */
static void tft_set_addr(uint16_t x0,uint16_t y0,uint16_t x1,uint16_t y1)
{
    printf("[DEBUG] tft_set_addr: x0=%d y0=%d x1=%d y1=%d\n", x0, y0, x1, y1);
    tft_cmd(0x2A);
    tft_data(x0>>8); tft_data(x0);
    tft_data(x1>>8); tft_data(x1);

    tft_cmd(0x2B);
    tft_data(y0>>8); tft_data(y0);
    tft_data(y1>>8); tft_data(y1);

    tft_cmd(0x2C);
}

void tft_draw_pixel(uint16_t x,uint16_t y,uint16_t c)
{
    uint8_t b[2] = {c>>8, c&0xFF};
    printf("[DEBUG] tft_draw_pixel: x=%d y=%d color=0x%04X\n", x, y, c);
    tft_set_addr(x,y,x,y);
    gpio_write(DC_PIN,1);
    spi_write(b,2);
}

void tft_fill(uint16_t c)
{
    uint8_t b[2] = {c>>8, c&0xFF};
    printf("[DEBUG] tft_fill: Filling screen with color 0x%04X\n", c);
    tft_set_addr(0,0,TFT_WIDTH-1,TFT_HEIGHT-1);
    gpio_write(DC_PIN,1);
    for(int i=0;i<TFT_WIDTH*TFT_HEIGHT;i++) {
        spi_write(b,2);
        if(i % (TFT_WIDTH * 10) == 0) printf("[DEBUG] tft_fill: %d pixels written\n", i);
    }
}

/* ---------------- Text ---------------- */
void tft_draw_char(uint16_t x,uint16_t y,char c,uint16_t col)
{
    if(c < 32 || c > 47) return;   // only this font range

    const uint8_t *f = font5x7[c-32];

    for(int i=0;i<5;i++)
        for(int j=0;j<7;j++)
            if(f[i] & (1<<j))
                tft_draw_pixel(x+i,y+j,col);
}

void tft_draw_string(uint16_t x,uint16_t y,const char *s,uint16_t col)
{
    while(*s)
    {
        tft_draw_char(x,y,*s,col);
        x += 6;
        s++;
    }
}


