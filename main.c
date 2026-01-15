#include "tft.h"
#include <stdio.h>
#include <time.h>
#include <unistd.h>

/* get CPU temperature */
float get_cpu_temp(void)
{
    FILE *f=fopen("/sys/class/thermal/thermal_zone0/temp","r");
    int t=0; fscanf(f,"%d",&t); fclose(f);
    return t/1000.0;
}

/* get IP address */
void get_ip(char *buf)
{
    FILE *f=popen("hostname -I","r");
    fgets(buf,32,f);
    pclose(f);
}

int main(void)
{
    char ip[32];
    char line[32];

    tft_init();
    tft_fill(BLACK);

    while(1)
    {
        tft_fill(BLACK);

        /* ---- Time ---- */
        time_t now=time(NULL);
        struct tm *tm=localtime(&now);
        sprintf(line,"%02d:%02d:%02d",
                tm->tm_hour,tm->tm_min,tm->tm_sec);
        tft_draw_string(10,10,"TIME",YELLOW);
        tft_draw_string(10,20,line,WHITE);

        /* ---- Temperature ---- */
        float t=get_cpu_temp();
        sprintf(line,"TEMP %.1fC",t);
        tft_draw_string(10,40,line,GREEN);

        /* ---- IP ---- */
        get_ip(ip);
        tft_draw_string(10,60,"IP:",YELLOW);
        tft_draw_string(10,70,ip,BLUE);

        sleep(1);
    }
}

