# desk-buddy

ESP32 firmware in C, built with [ESP-IDF](https://docs.espressif.com/projects/esp-idf/) v5.x.

## Build and flash

Load ESP-IDF into the shell first (`. <path-to-esp-idf>/export.sh`), then:

```sh
idf.py set-target esp32      # once; or esp32s3, esp32c3, esp32c6, ...
idf.py menuconfig            # optional; project options are under "Desk Buddy"
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor   # some boards show up as /dev/ttyACM0
```

Exit the monitor with `Ctrl+]`.

## Layout

- `main/main.c`: entry point (`app_main`)
- `main/Kconfig.projbuild`: project options shown in menuconfig
- `sdkconfig.defaults`: tracked configuration defaults
- `components/`: create this for reusable drivers and modules; it is picked up automatically
