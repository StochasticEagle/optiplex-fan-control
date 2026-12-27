# OptiPlex Linear Fan Control Service

#### A userspace utility for controlling Dell OptiPlex CPU fans based on temperature

**The Hardware Problem:** Dell OptiPlex BIOS often uses a "step-function" fan curve that remains silent until thermal throttling occurs, possibly never reaching full speed, or jumps to 100% RPM instantly even under no load.

**The Software Fix:** This package provides a compiled C daemon that implements a smooth, linear ramp based on real-time CPU Package temperatures. It includes a bypass tool to disable onboard Dell BIOS fan management during operation and restores it gracefully on shutdown via systemd.

Daemon and package code written with the grateful assistance of Gemini and ChatGPT.

### Key Features
* **Auto-Discovery:** Automatically locates `coretemp` and `dell_smm` sensors by hardware label, making it resistant to kernel load-order changes.
* **Journal Integration:** Logging to `journalctl` for service errors.
* **Journal Integration:** Optional real-time logging to `journalctl` for monitoring thermal performance.
* **Linear Ramping:** Smooth PWM transitions to eliminate "fan chirping."
* **PID Control:** Proportional-integral-derivative control option, balances noise and temperature.

### Usage
The program installs as a systemd service and runs automatically on boot.

* **Configuration:** `/etc/optiplex-fan-config`
* **Service Name:** `optiplex-fan.service`

Standard system service calls:
```bash
sudo systemctl status optiplex-fan
journalctl -u optiplex-fan -f
```

#### Config File
Settings are migrated upon installation and defaults used for new settings.
Example config file below

```bash
# Dell OptiPlex Fan Control Configuration -----------------------------------
#
# Temperature settings (degrees Celsius):
#    T_MIN     Minimum temperature: 0 to 105 (default: 40)
#    T_MAX     Maximum temperature: T_MIN+1 to 105 (default: 80)
# Fan PWM settings (0-255, 255 = 100%):
#    P_MIN     Minimum fan speed: 0 to 255 (default: 40)
#    P_MAX     Maximum fan speed: P_MIN to 255 (default: 255)
#
#    P_MIN below a certain value may not turn the fan. Verify with your fan.
# Monitoring interval:
#    INTERVAL  Temperature polling interval in seconds: 1 to 30 (default: 2)
# Logging temperature data:
#    LOGGING   Boolean value: 0 for off, 1 for on.  Logs after INTERVAL time.
# Control Mode Settings:
#    CONTROL_MODE    Boolean value: 0 for linear, 1 for PID loop.
#    Kp    Proportional gain: 
#    Ki    Integral gain: 
#    Kd    Derivative gain: 
#
# Invalid values are automatically corrected to safe defaults.
#----------------------------------------------------------------------------

T_MIN=40
T_MAX=80
P_MIN=40
P_MAX=255
INTERVAL=2
LOGGING=0
CONTROL_MODE=0
Kp=1.0
Ki=1.0
Kd=1.0
```

## Caveats

* KDE Power Management: On some distros, KDE may override thermal profiles. Disable automatic idle power save (which sticks the PC into permanent powersave).  In KDE Plasma 6 this can be done in `System Settings` -> `Power Management` -> `Other Settings` -> `Switch to power profile`: set to `Leave unchanged`.
* i8kctl can conflict with this program, remove it prior to installing or running.


## Building
For an optimized production build:

```bash
make clean
make CFLAGS="-Os -Wall -Wextra -ffunction-sections -fdata-sections" LDFLAGS="-Wl,--gc-sections"
make strip
```

## dell-bios-fan-control

This is used to switch between the Daemon and standard BIOS control. Allows fan control by bios or i8kctl utils.<br>
This, and only this, program is under the GPLv2 license.  See `dell-bios-fan-control.c` for more info.
Credit to: Tom TomFreudenberg and Carlos Alberto Lopez Perez 

https://github.com/TomFreudenberg/dell-bios-fan-control <br>
https://github.com/clopez/dellfan

### dell-bios-fan-control Usage

This program is included and used by the `optiplex-fan.service` automatically and is not intended to be manually called.
The BIOS of some Dell PCs (9560 laptops, ...) will override the speed you set unless you disable the BIOS control.
