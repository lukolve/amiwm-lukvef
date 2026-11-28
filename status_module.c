#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>

#include "libami.h"

extern void (*md_periodic_func)(void);

void docmd(XEvent *e, void *callback)
{
  ((void (*)(Window))callback)(e->xany.window);
}

static void get_volume_str(char *out, size_t max_len)
{
    char buf[64];
    FILE *fp;

    /* 1. PipeWire / WirePlumber (štandard na novom Debiane / RPi OS) */
    fp = popen("wpctl get-volume @DEFAULT_AUDIO_SINK@ 2>/dev/null", "r");
    if (fp) {
        if (fgets(buf, sizeof(buf), fp) != NULL && strncmp(buf, "Volume:", 7) == 0) {
            double val = 0.0;
            bool muted = (strstr(buf, "[MUTED]") != NULL);
            if (sscanf(buf + 7, "%lf", &val) == 1) {
                pclose(fp);
                if (muted)
                    snprintf(out, max_len, "MUTE");
                else
                    snprintf(out, max_len, "%d%%", (int)(val * 100.0 + 0.5));
                return;
            }
        }
        pclose(fp);
    }

    /* 2. PulseAudio / pipewire-pulse */
    fp = popen("pactl get-sink-volume @DEFAULT_SINK@ 2>/dev/null | grep -o '[0-9]*%' | head -n1", "r");
    if (fp) {
        if (fgets(buf, sizeof(buf), fp) != NULL && strlen(buf) > 1) {
            buf[strcspn(buf, "\r\n")] = 0;
            snprintf(out, max_len, "%s", buf);
            pclose(fp);
            return;
        }
        pclose(fp);
    }

    /* 3. ALSA fallback */
    fp = popen("amixer get Master 2>/dev/null | grep -o '[0-9]*%' | head -n1", "r");
    if (fp) {
        if (fgets(buf, sizeof(buf), fp) != NULL && strlen(buf) > 1) {
            buf[strcspn(buf, "\r\n")] = 0;
            snprintf(out, max_len, "%s", buf);
            pclose(fp);
            return;
        }
        pclose(fp);
    }

    snprintf(out, max_len, "N/A");
}

static void get_wifi_str(char *out, size_t max_len)
{
    char buf[128];
    FILE *fp;

    /* 1. NetworkManager (nmcli) - predvolené na Debiane / RPi OS */
    fp = popen("nmcli -t -f ACTIVE,SSID dev wifi 2>/dev/null | grep '^yes:' | cut -d: -f2- | head -n1", "r");
    if (fp) {
        if (fgets(buf, sizeof(buf), fp) != NULL && strlen(buf) > 1) {
            buf[strcspn(buf, "\r\n")] = 0;
            snprintf(out, max_len, "%s", buf);
            pclose(fp);
            return;
        }
        pclose(fp);
    }

    /* 2. Wireless tools fallback (iwgetid) */
    fp = popen("iwgetid -r 2>/dev/null", "r");
    if (fp) {
        if (fgets(buf, sizeof(buf), fp) != NULL && strlen(buf) > 1) {
            buf[strcspn(buf, "\r\n")] = 0;
            snprintf(out, max_len, "%s", buf);
            pclose(fp);
            return;
        }
        pclose(fp);
    }

    snprintf(out, max_len, "Off");
}

static void update_status(void)
{
    char wifi[64];
    char vol[32];
    char combined[128];

    get_wifi_str(wifi, sizeof(wifi));
    get_volume_str(vol, sizeof(vol));

    snprintf(combined, sizeof(combined), "WiFi: %s | Vol: %s", wifi, vol);
    md_update_status(combined);
}

static void periodic_func(void)
{
    update_status();
}

int main(int argc, char *argv[])
{
    char *arg = md_init(argc, argv);
    (void)arg;

    md_periodic_func = periodic_func;

    /* Prvotná aktualizácia hneď po štarte */
    update_status();

    /* Hlavná slučka (volá periodic_func každých 5 sekúnd) */
    md_main_loop();

    return 0;
}
