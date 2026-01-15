#include "tft.h"
#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/spi/spidev.h>
#include <string.h>

/* ---------------- GPIO numbers (BCM) ---------------- */
#define DC_PIN   25
#define RST_PIN  24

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

/* ---------------- GPIO sysfs ---------------- */
static void gpio_export(int pin)
{
    char b[16];
    int fd = open("/sys/class/gpio/export", O_WRONLY);
    sprintf(b,"%d",pin);
    write(fd,b,strlen(b));
    close(fd);
}

static void gpio_dir(int pin,const char *d)
{
    char p[64];
    sprintf(p,"/sys/class/gpio/gpio%d/direction",pin);
    int fd=open(p,O_WRONLY);
    write(fd,d,strlen(d));
    close(fd);
}

static void gpio_write(int pin,int v)
{
    char p[64];
    sprintf(p,"/sys/class/gpio/gpio%d/value",pin);
    int fd=open(p,O_WRONLY);
    write(fd,v?"1":"0",1);
    close(fd);
}

/* ---------------- SPI ---------------- */
static void spi_init(void)
{
    uint8_t mode = 0;
    uint32_t speed = 8000000;

    spi_fd = open("/dev/spidev0.0",O_RDWR);
    ioctl(spi_fd,SPI_IOC_WR_MODE,&mode);
    ioctl(spi_fd,SPI_IOC_WR_MAX_SPEED_HZ,&speed);
}

static void spi_write(uint8_t *d,int l)
{
    write(spi_fd,d,l);
}

/* ---------------- TFT low level ---------------- */
static void tft_cmd(uint8_t c)
{
    gpio_write(DC_PIN,0);
    spi_write(&c,1);
}

static void tft_data(uint8_t d)
{
    gpio_write(DC_PIN,1);
    spi_write(&d,1);
}

/* ---------------- TFT reset ---------------- */
static void tft_reset(void)
{
    gpio_write(RST_PIN,0);
    usleep(100000);
    gpio_write(RST_PIN,1);
    usleep(100000);
}

/* ---------------- TFT init ---------------- */
void tft_init(void)
{
    gpio_export(DC_PIN);
    gpio_export(RST_PIN);

    gpio_dir(DC_PIN,"out");
    gpio_dir(RST_PIN,"out");

    spi_init();
    tft_reset();

    // ---- ST7735 init ----
    tft_cmd(0x01);        // SWRESET
    usleep(150000);

    tft_cmd(0x11);        // SLPOUT
    usleep(150000);

    tft_cmd(0x3A);        // COLMOD
    tft_data(0x05);      // 16-bit color

    tft_cmd(0x36);        // MADCTL
    tft_data(0xC8);      // rotation

    tft_cmd(0x29);        // DISPON
    usleep(100000);
}

/* ---------------- Drawing ---------------- */
static void tft_set_addr(uint16_t x0,uint16_t y0,uint16_t x1,uint16_t y1)
{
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

    tft_set_addr(x,y,x,y);
    gpio_write(DC_PIN,1);
    spi_write(b,2);
}

void tft_fill(uint16_t c)
{
    uint8_t b[2] = {c>>8, c&0xFF};

    tft_set_addr(0,0,TFT_WIDTH-1,TFT_HEIGHT-1);
    gpio_write(DC_PIN,1);

    for(int i=0;i<TFT_WIDTH*TFT_HEIGHT;i++)
        spi_write(b,2);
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

