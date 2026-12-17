# Pico Explorer Clock

This project displays a clock on a
[Pico Explorer Base](https://shop.pimoroni.com/products/pico-explorer-base). I used this project to better understand:

1. Using [the pimoroni graphics library](https://github.com/pimoroni/pimoroni-pico/tree/main/libraries/pico_graphics),
including drawing lines and text.
2. Using timing functions like `add_repeating_timer_ms`.
3. Using a more complex project structure and CMake setup.

## Hardware Prerequisites

First, you need the right hardware:

1. A Raspberry Pi Pico
2. A Pimoroni Pico Explorer Base
3. A [Waveshare RTC
DS3231](https://www.waveshare.com/wiki/Pico-RTC-DS3231) (adds real-time clock support)

It should not matter whether you have a Pico that supports wireless or
not. The code is built for a first-generation pico (i.e. RP2040), but should
work with the Pico Explorer Base and a Pico 2 (RP2350).

## Building and Installing

You also need a working development environment. I currently run builds in a docker container created using the `Dockerfile`
found in the root of this repository, which itself comes from [the template
repository I use in a lot of other projects](https://github.com/lichen-community-systems/pi-pico-project-template).

From the root of the repository, build the container using a command like:

```
podman build --tag pico-sdk .
```

You can then use commands like the following:

```
mkdir -p build
cd build
distrobox enter pico-sdk
cmake ..
make -j16
```

Once you've created binaries, flash them to a microcontroller by putting it in
bootsel mode. For the initial flash, you will need to hold the bootsel button on
the board and either reset or power cycle it.


Once the microcontroller is in bootsel mode, it will show up as a USB drive.
Copy the `.uf2` binary onto the drive, it will restart and load the binary.

Once the binary is installed, the binary built here adds support for
entering bootsel mode by double-tapping reset (note that many units including
the original Pico lack a reset button, so you'll need to power cycle those).

## Usage

Once you've build and installed the binary, the display on the Pico Explorer
Base will show an analog clock with a digital clock overlaid at the bottom.

The left buttons (a and b) set the hour. The right buttons (x and y) set the
minute. Hold both right buttons to set the seconds to zero.  Hold both left
buttons to switch the display between 24 hour and 12 hour time.
