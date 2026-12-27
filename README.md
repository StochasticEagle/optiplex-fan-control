# OptiPlex Fan Control Service

#### A utility for controlling Dell OptiPlex CPU fans based on temperature

**The Hardware Problem:** Dell OptiPlex BIOS often uses a "step-function" fan curve that remains silent until thermal throttling occurs, possibly never reaching full speed, or jumps to 100% RPM instantly even under no load.

**The Software Fix:** This package provides a compiled C daemon that implements a smooth, linear ramp based on real-time CPU Package temperatures. It includes a bypass tool to disable onboard Dell BIOS fan management during operation and restores it gracefully on shutdown via systemd.

Daemon and package code written with the grateful assistance of Gemini and ChatGPT.

### Key Features
* **Auto-Discovery:** Automatically locates `coretemp` and `dell_smm` sensors by hardware label, making it resistant to kernel load-order changes.
* **Journal Integration:** Logging to `journalctl` for service errors.
* **Journal Integration:** Optional real-time logging to `journalctl` for monitoring thermal performance.
* **Linear Ramping:** Smooth PWM transitions to eliminate "fan chirping."
* **Curved Ramping:** Balanced control option for noise and temperature.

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
#
# Fan PWM settings (0-255, 255 = 100%):
#    P_MIN     Minimum fan speed: 0 to 255 (default: 40)
#    P_MAX     Maximum fan speed: P_MIN to 255 (default: 255)
#    P_MIN below a certain value may not turn the fan. Verify with your fan.
#
# Monitoring interval:
#    INTERVAL  Temperature polling interval in seconds: 1 to 30 (default: 2)
# Logging temperature data:
#    LOGGING   Boolean value: 0 for off, 1 for on.  Logs after INTERVAL time.
#
# Logging temperature data:
#    LOGGING   Boolean value: 0 for off, 1 for on.  Logs after INTERVAL time.
#
# Control Mode Settings:
#    CONTROL_MODE    Boolean value: 0 for linear, 1 for curved.
#    GAMMA           Value for curvature: 10 to 40 (default: 22)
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
GAMMA = 22
```

## Caveats

* KDE Power Management: On some distros, KDE may override thermal profiles. Disable automatic idle power save (which sticks the PC into permanent powersave).  In KDE Plasma 6 this can be done in `System Settings` -> `Power Management` -> `Other Settings` -> `Switch to power profile`: set to `Leave unchanged`.
* i8kctl can conflict with this program, remove it prior to installing or running.
* Some dell models (especially laptops) may behave weird with bios fan control disabled: Lattitude E6420, M4600, 9560


## Building
For an optimized production build:

```bash
make clean
make
make strip
```

## Dell SMBIOS Information

Dell SMBIOS commands are used to switch between the Daemon and standard Dell SMBIOS control.  Only a small subset, to enable or disable SMBIOS fan control, are used.  This program lacks a general Dell SMBIOS interface. <br>
Credit for figuring this out goes to: 
Andrew Paprocki, B. Rouille, Jonathan Buzzard, Tom Freudenberg, and Carlos Alberto Lopez Perez.

https://brouille.tuxfamily.org/junk/fan.c <br>
https://github.com/clopez/dellfan <br>
https://github.com/TomFreudenberg/dell-bios-fan-control <br>
https://github.com/vitorafsr/i8kutils <br>
<br><br>

| Command | Function | Arguments / Notes |
|---|---|---|
| `0x0025` | Get current fan status | Fan |
| `0x00a3` | Get current speed indicator of a fan | Fan |
| `0x01a3` | Set fan speed | Fan, speed |
| `0x02a3` | Get fan RPM | Fan |
| `0x03a3` | Unknown | 1 byte |
| `0x04a3` | Get nominal fan speed | 2 arguments |
| `0x05a3` | Get fan tolerance speed | 2 arguments |
| `0x10a3` | Get sensor temperature | Sensor number |
| `0x11a3` | Unknown | — |
| `0x12a3` | NBSVC functions | See subcommands below |
| `0x21a3` | Unknown | 2 arguments: 1 byte (or `0x16`) + 1 byte |
| `0x22a3` | Get charger information | 1 argument |
| `0x23a3` | Unknown | 4 arguments: 2 × byte, 1 × word, 1 × dword |
| `0x24a3` | Get adapter information status | 1 argument or `0x03` |
| `0x30a3` | Disable SMBIOS method 1 | None |
| `0x31a3` | Enable SMBIOS method 1 | None |
| `0x32a3` | Enable fan | None |
| `0x33a3` | Unknown | None |
| `0x34a3` | Disable SMBIOS method 2 | None |
| `0x35a3` | Enable SMBIOS method 2 | None |
| `0x36a3` | Get hotkey scancode list | Arguments documented in diagnostics |
| `0x37a3` | Unknown | None |
| `0x40a3` | Get docking state | None |
| `0xf0a3` | Unknown | 2 arguments |
| `0xfea3` | Check SMBIOS version | 1 argument |
| `0xffa3` | Check SMBIOS interface | Returns `"DELLDIAG"` |


NBSVC subcommands (`0x12a3`):

| Argument | Function |
|---|---|
| `0x0003` | NBSVC Query |
| `0x0000` | NBSVC Clear |
| `0x0122` | NBSVC Start Trend |
| `0x0100` | NBSVC Stop Trend |
| `0x02??` | NBSVC Read |

