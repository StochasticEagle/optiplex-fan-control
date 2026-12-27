/* This program written with the assistance of AI.  It is in the Public Domain.
*
*  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
*  INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
*  PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
*  HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
*  OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
*  SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
*/

#include <dirent.h>
#include <stdint.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/io.h>
#include <unistd.h>
#include <math.h>

/* Matches the file location defined in PKGBUILD */
#define CONFIG_PATH "/etc/optiplex-fan-config"
#define DISABLE_DELL_SMBIOS 0x34A3    /* See README.md */
#define ENABLE_DELL_SMBIOS  0x35A3    /* See README.md */

/* Robustly find the hwmon directory for a specific driver name */
static int make_hwmon_path(char *dst, size_t size, const char *name, const char *suffix)
{
    int n = snprintf(dst, size, "/sys/class/hwmon/%s%s", name, suffix);
    
    return n >= 0 && (size_t)n < size;
}

char* find_hwmon_by_name(const char* name)
{
    static char path[256];
    char buffer[256];
    DIR *dir = opendir("/sys/class/hwmon");
    if (!dir) return NULL;

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL)
    {
        if (entry->d_name[0] == '.') continue;
        if (!make_hwmon_path(path, sizeof(path), entry->d_name, "/name")) continue;
        /*snprintf(path, sizeof(path), "/sys/class/hwmon/%s/name", entry->d_name);*/
        FILE *f = fopen(path, "r");
        if (f)
        {
            if (fgets(buffer, sizeof(buffer), f) && strstr(buffer, name))
            {
                fclose(f);
                closedir(dir);
                if (!make_hwmon_path(path, sizeof(path), entry->d_name, "")) continue;
                return path;
            }
            fclose(f);
        }
    }
    closedir(dir);
    return NULL;
}

/* Find specific temp path by driver name and internal label (e.g., Package id 0) */
char* find_specific_temp_path(const char* driver_name, const char* target_label)
{
    static char final_path[256];
    char path[256], buffer[256];
    DIR *dir = opendir("/sys/class/hwmon");
    if (!dir) return NULL;

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL)
    {
        if (entry->d_name[0] == '.') continue;
        if (!make_hwmon_path(path, sizeof(path), entry->d_name, "/name")) continue;
        /*snprintf(path, sizeof(path), "/sys/class/hwmon/%s/name", entry->d_name);*/
        FILE *f = fopen(path, "r");
        if (f)
        {
            if (fgets(buffer, sizeof(buffer), f) && strstr(buffer, driver_name))
            {
                fclose(f);
                for (int i = 1; i <= 10; i++)
                {
                    /*snprintf(path, sizeof(path), "/sys/class/hwmon/%s/temp%d_label", entry->d_name, i);*/
                    int n = snprintf(path, sizeof(path), "/sys/class/hwmon/%s/temp%d_label", entry->d_name, i);
                    if (n < 0 || (size_t)n >= sizeof(path)) continue;
                    
                    FILE *fl = fopen(path, "r");
                    if (fl)
                    {
                        if (fgets(buffer, sizeof(buffer), fl) && strstr(buffer, target_label))
                        {
                            fclose(fl);
                            /*snprintf(final_path, sizeof(final_path), "/sys/class/hwmon/%s/temp%d_input", entry->d_name, i);*/
                            int n = snprintf(final_path, sizeof(final_path), "/sys/class/hwmon/%s/temp%d_input", entry->d_name, i);
                            if (n < 0 || (size_t)n >= sizeof(final_path)) continue;
                            closedir(dir);
                            return final_path;
                        }
                        fclose(fl);
                    }
                }
            }
            else
            {
                fclose(f);
            }
        }
    }
    closedir(dir);
    return NULL;
}

int dell_smcontrol(const uint32_t smm_cmd)
{
    uint16_t ax_result;
    uint32_t eax_result;
    int retval;

    /* Get IO Permission for the Dell SMM ports */
    if (ioperm(0x84, 4, 1) || ioperm(0xB2, 4, 1))
    {
        fprintf(stderr, "ERROR: ioperm failed.  Verify running with root privileges.\n");
        exit(EXIT_FAILURE);
    }

    #if defined(__i386__)
    asm volatile("xorl %%ebx,%%ebx\n\t"
                 "xorl %%ecx,%%ecx\n\t"
                 "xorl %%edx,%%edx\n\t"
                 "xorl %%esi,%%esi\n\t"
                 "xorl %%edi,%%edi\n\t"
                 "out %%al,$0xb2\n\t"
                 "out %%al,$0x84\n\t"
                 "movw %%ax, %2\n\t"
                 "movl %%eax, %1\n\t"
                 "pushfl\n\t"
                 "popl %%eax\n\t"
                 "andl $1,%%eax\n"
                 : "=a"(retval), "=r"(eax_result), "=m"(ax_result)
                 : "0"(smm_cmd)
                 : "%ebx", "%ecx", "%edx", "%esi", "%edi");
    
    #elif defined(__x86_64__)
    asm volatile("xorl %%ebx,%%ebx\n\t"
                 "xorl %%ecx,%%ecx\n\t"
                 "xorl %%edx,%%edx\n\t"
                 "xorl %%esi,%%esi\n\t"
                 "xorl %%edi,%%edi\n\t"
                 "out %%al,$0xb2\n\t"
                 "out %%al,$0x84\n\t"
                 "movw %%ax, %2\n\t"
                 "movl %%eax, %1\n\t"
                 "pushfq\n\t"
                 "popq %%rax\n\t"
                 "andl $1,%%eax\n"
                 : "=a"(retval), "=r"(eax_result), "=m"(ax_result)
                 : "0"(smm_cmd)
                 : "%ebx", "%ecx", "%edx", "%esi", "%edi");
    #else
        #error "Unsupported architecture!"
    #endif

    /* Release I/O permissions for the Dell SMM ports */
    ioperm(0x84, 4, 0);
    ioperm(0xB2, 4, 0);
    
    if ((uint16_t)eax_result == 0xffff || eax_result == smm_cmd || retval != 0)
    {
        return 1;
    }
    
    return 0;
}

volatile sig_atomic_t bRunning = 0;
void signal_handler(int signum)
{
    switch (signum)
    {
        case SIGTERM:
        case SIGINT:
        case SIGQUIT:
            bRunning = 0;
            break;
    }
}

int main()
{
    FILE *fp;
    long temp_raw;
    int t_cur, pwm_delta, pwm;
    
    struct sigaction sa = {0};
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    /* Default values */
    int t_min = 40, t_max = 80, p_min = 40, p_max = 255, interval = 2, logging = 0, control_mode = 0, gamma = 22;
    double gval;

    /* Load Config from flat file */
    fp = fopen(CONFIG_PATH, "r");
    if (fp)
    {
        char line[160];
        int value;
        char extra;
    
        while (fgets(line, sizeof(line), fp))
        {
            if (sscanf(line, "T_MIN=%d %c", &value, &extra) == 1)
                t_min = value;
            else if (sscanf(line, "T_MAX=%d %c", &value, &extra) == 1)
                t_max = value;
            else if (sscanf(line, "P_MIN=%d %c", &value, &extra) == 1)
                p_min = value;
            else if (sscanf(line, "P_MAX=%d %c", &value, &extra) == 1)
                p_max = value;
            else if (sscanf(line, "INTERVAL=%d %c", &value, &extra) == 1)
                interval = value;
            else if (sscanf(line, "LOGGING=%d %c", &value, &extra) == 1)
                logging = value;
            else if (sscanf(line, "CONTROL_MODE=%d %c", &value, &extra) == 1)
                control_mode = value;
            else if (sscanf(line, "GAMMA=%d %c", &value, &extra) == 1)
                gamma = value;
        }

        fclose(fp);
    }
    else
    {
        fprintf(stderr, "ERROR: Config file %s could not be opened.  Using default values.\n", CONFIG_PATH);
    }

    /* Validate config file values */
    if ((t_min < 0) || (t_min >= 105))
    {
        t_min = 40;
        fprintf(stderr, "Warning: Check %s.  T_MIN out of range, using default T_MIN of 40 °C.\n", CONFIG_PATH);
    }

    if ((t_max > 105) || (t_max <= t_min))
    {
        t_max = (t_min < 80 ) ? 80 : t_min + 1;
        fprintf(stderr, "Warning: Check %s.  T_MAX out of range, using T_MAX of %d °C.\n", CONFIG_PATH, t_max);
    }

    if ((p_min < 0) || (p_min > 255))
    {
        p_min = 40;
        fprintf(stderr, "Warning: Check %s.  P_MIN out of range, using default P_MIN of 40.\n", CONFIG_PATH);
    }
    
    if ((p_max < p_min) || (p_max > 255))
    {
        p_max = 255;
        fprintf(stderr, "Warning: Check %s.  P_MAX out of range, using default P_MAX of 255.\n", CONFIG_PATH);
    }

    if ((interval < 1) || (interval > 30))
    {
        interval = 2;
        fprintf(stderr, "Warning: Check %s.  INTERVAL out of range, using default INTERVAL of 2 seconds.\n", CONFIG_PATH);
    }

    if ((logging != 0) && (logging != 1))
    {
        logging = 0;
        fprintf(stderr, "Warning: Check %s. LOGGING must be 0 or 1; using default LOGGING of 0.\n", CONFIG_PATH);
    }

    if ((control_mode != 0) && (control_mode != 1))
    {
        control_mode = 0;
        fprintf(stderr, "Warning: Check %s. CONTROL_MODE must be 0 or 1; using default CONTROL_MODE of 0.\n", CONFIG_PATH);
    }

    if ((gamma < 10) || (gamma > 40))
    {
        gamma = 22;
        fprintf(stderr, "Warning: Check %s.  GAMMA out of range, using default GAMMA of 22.\n", CONFIG_PATH);
    }
    
    gval = gamma/10.0;

    /* Find the Package Temp */
    char *temp_path = find_specific_temp_path("coretemp", "Package id 0");

    /* Find the Dell PWM */
    char *dell_base = find_hwmon_by_name("dell_smm");
    char pwm_path[256];
    if (dell_base) {
        snprintf(pwm_path, 256, "%s/pwm1", dell_base);
    }

    if (!temp_path || !dell_base) {
        fprintf(stderr, "Critical Error: Could not find Package Temp or Dell Fan!\n");
        return 1;
    }

    /* Disable Dell SMBIOS control of fans */
    if(dell_smcontrol(DISABLE_DELL_SMBIOS) == 1)
    {
        fprintf(stderr, "ERROR: Failed to disable Dell SMBIOS fan control!\n");
        exit(EXIT_FAILURE);
    }
    else
    {
        printf("Dell SMBIOS Fan Control Disabled.\n");
    
        printf("Optiplex Fan Control Initialized.\n");
        printf("  - Thermal Source: %s\n", temp_path);
        printf("  - Fan Controller: %s\n", pwm_path);
        fflush(stdout);

        bRunning = 1;

        /* Register signal handlers */
        sigaction(SIGTERM, &sa, NULL);
        sigaction(SIGINT,  &sa, NULL);
        sigaction(SIGQUIT, &sa, NULL);
    }

    while (bRunning == 1)
    {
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

        /* Calculate PWM based on CONTROL_MODE */
        if (t_cur <= t_min)
        {
            pwm = p_min;
        }
        else if (t_cur >= t_max)
        {
            pwm = p_max;
        }
        else
        {
            if (control_mode == 0)
            {
                /* Calculate Linear PWM */
                pwm = p_min + (t_cur - t_min) * (p_max - p_min) / (t_max - t_min);
            }
            else
            {
                /* Calculate Curved PWM */
                pwm_delta = (int)(round( (p_max - p_min) * pow( ((double)(t_cur - t_min) / (t_max - t_min)), gval) ));
                pwm = p_min + pwm_delta;
            }
        }

        /* Write PWM to Dell SMM */
        fp = fopen(pwm_path, "w");
        if (fp != NULL)
        {
            fprintf(fp, "%d", pwm);
            fclose(fp);
        }

        /* Temperature Data Journal Logging */
        if (logging)
        {
            printf("Temp: %d C | PWM: %d\n", t_cur, pwm);
            fflush(stdout);
        }

        sleep(interval);
    }

    /* Enable Dell SMBIOS control of fans before exiting */
    if(dell_smcontrol(ENABLE_DELL_SMBIOS) == 1)
    {
        fprintf(stderr, "ERROR: Failed to enable Dell SMBIOS fan control!\n");
        return EXIT_FAILURE;
    }
    else
    {
        printf("Dell SMBIOS Fan Control Enabled.\n");
        return EXIT_SUCCESS;
    }    
}
