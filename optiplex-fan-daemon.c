#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Matches the flat-file location defined in your PKGBUILD */
#define CONFIG_PATH "/etc/optiplex-fan-config"

/* Robustly find the hwmon directory for a specific driver name */
char* find_hwmon_by_name(const char* name) {
    static char path[256];
    char buffer[256];
    DIR *dir = opendir("/sys/class/hwmon");
    if (!dir) return NULL;

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] == '.') continue;

        snprintf(path, sizeof(path), "/sys/class/hwmon/%s/name", entry->d_name);
        FILE *f = fopen(path, "r");
        if (f) {
            if (fgets(buffer, sizeof(buffer), f) && strstr(buffer, name)) {
                fclose(f);
                closedir(dir);
                snprintf(path, sizeof(path), "/sys/class/hwmon/%s", entry->d_name);
                return path;
            }
            fclose(f);
        }
    }
    closedir(dir);
    return NULL;
}

/* Find specific temp path by driver name and internal label (e.g., Package id 0) */
char* find_specific_temp_path(const char* driver_name, const char* target_label) {
    static char final_path[256];
    char path[256], buffer[256];
    DIR *dir = opendir("/sys/class/hwmon");
    if (!dir) return NULL;

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] == '.') continue;

        snprintf(path, sizeof(path), "/sys/class/hwmon/%s/name", entry->d_name);
        FILE *f = fopen(path, "r");
        if (f) {
            if (fgets(buffer, sizeof(buffer), f) && strstr(buffer, driver_name)) {
                fclose(f);
                for (int i = 1; i <= 10; i++) {
                    snprintf(path, sizeof(path), "/sys/class/hwmon/%s/temp%d_label", entry->d_name, i);
                    FILE *fl = fopen(path, "r");
                    if (fl) {
                        if (fgets(buffer, sizeof(buffer), fl) && strstr(buffer, target_label)) {
                            fclose(fl);
                            snprintf(final_path, sizeof(final_path), "/sys/class/hwmon/%s/temp%d_input", entry->d_name, i);
                            closedir(dir);
                            return final_path;
                        }
                        fclose(fl);
                    }
                }
            } else {
                fclose(f);
            }
        }
    }
    closedir(dir);
    return NULL;
}

int main() {
    FILE *fp;
    long temp_raw;
    int t_cur, pwm;

    /* Default values matching your optiplex-fan-config */
    int t_min = 40, t_max = 80, p_min = 40, p_max = 255, interval = 2;

    /* Load Config from flat file */
    fp = fopen(CONFIG_PATH, "r");
    if (fp) {
        char line[512];
        while (fgets(line, sizeof(line), fp)) {
            if (sscanf(line, "T_MIN=%d", &t_min)) continue;
            if (sscanf(line, "T_MAX=%d", &t_max)) continue;
            if (sscanf(line, "P_MIN=%d", &p_min)) continue;
            if (sscanf(line, "P_MAX=%d", &p_max)) continue;
            if (sscanf(line, "INTERVAL=%d", &interval)) continue;
        }
        fclose(fp);
    }

    /* 1. Find the Package Temp */
    char *temp_path = find_specific_temp_path("coretemp", "Package id 0");

    /* 2. Find the Dell PWM */
    char *dell_base = find_hwmon_by_name("dell_smm");
    char pwm_path[256];
    if (dell_base) {
        snprintf(pwm_path, 256, "%s/pwm1", dell_base);
    }

    if (!temp_path || !dell_base) {
        fprintf(stderr, "Critical Error: Could not find Package Temp or Dell Fan!\n");
        return 1;
    }

    printf("Optiplex Fan Control Initialized.\n");
    printf("  - Thermal Source: %s\n", temp_path);
    printf("  - Fan Controller: %s\n", pwm_path);
    fflush(stdout);

    while (1) {
        /* Read Temperature */
        fp = fopen(temp_path, "r");
        if (fp == NULL) {
            fprintf(stderr, "Error opening temp file\n");
            sleep(interval);
            continue;
        }
        if (fscanf(fp, "%ld", &temp_raw) != 1) {
            fclose(fp);
            continue;
        }
        fclose(fp);

        t_cur = (int)(temp_raw / 1000);

        /* Calculate Linear PWM */
        if (t_cur <= t_min) {
            pwm = p_min;
        } else if (t_cur >= t_max) {
            pwm = p_max;
        } else {
            pwm = p_min + (t_cur - t_min) * (p_max - p_min) / (t_max - t_min);
        }

        /* Write PWM to Dell SMM */
        fp = fopen(pwm_path, "w");
        if (fp != NULL) {
            fprintf(fp, "%d", pwm);
            fclose(fp);
        }

        /* Immediate Journal Logging */
        printf("Temp: %d C | PWM: %d\n", t_cur, pwm);
        fflush(stdout);

        sleep(interval);
    }
    return 0;
}
