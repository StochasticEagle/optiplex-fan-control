# OptiPlex Linear Fan Control Service

#### A userspace utility for controlling Dell OptiPlex CPU fans based on temperature

**The Hardware Problem:** Dell OptiPlex BIOS often uses a "step-function" fan curve that remains silent until thermal throttling occurs, then jumps to 100% RPM instantly.

**The Software Fix:** This package provides a compiled C daemon that implements a smooth, linear ramp based on real-time CPU Package temperatures. It includes a bypass tool to disable onboard Dell BIOS fan management during operation and restores it gracefully on shutdown via systemd.

Daemon and package code written with the grateful assistance of Gemini.

### Key Features
* **Auto-Discovery:** Automatically locates `coretemp` and `dell_smm` sensors by hardware label, making it resistant to kernel load-order changes.
* **Journal Integration:** Real-time logging to `journalctl` for monitoring thermal performance.
* **Linear Ramping:** Smooth PWM transitions to eliminate "fan chirping."

### Usage
The program installs as a systemd service and runs automatically on boot.

* **Configuration:** `/etc/optiplex-fan-config`
* **Service Name:** `optiplex-fan.service`

Standard system service calls:
```bash
sudo systemctl status optiplex-fan
journalctl -u optiplex-fan -f
```


## dell-bios-fan-control

This is used to switch between the Daemon and standard BIOS control. Allows fan control by bios or i8kctl utils.

Credit to: Tom TomFreudenberg and Carlos Alberto Lopez Perez 

https://github.com/TomFreudenberg/dell-bios-fan-control 

https://github.com/clopez/dellfan

### Usage

To enable SMBIOS control:

```dell-bios-fan-control 1```

To disable SMBIOS control:

```dell-bios-fan-control 0 ```

After disabling SMBIOS control of fans you can set fan speed by i8kctl:

```i8kctl fan 1 1```
  

## Caveats

* The BIOS of some newer Dell laptops (9560, ...) will override the speed you set unless you disable the BIOS control.

* This tool allows to enable or disable bios control of fans to use i8kmon instead

* Driver Dependency: Requires the `dell-smm-hwmon` kernel module to be loaded.

* KDE Power Management: On some distros, KDE may override thermal profiles. Disable automatic idle power save (which sticks the PC into permanent powersave).  In KDE Plasma 6 this can be done in `System Settings` -> `Power Management` -> `Other Settings` -> `Switch to power profile`: set to `Leave unchanged`.
