# Fast start:

```shell
cd rtos-bench
cmake -S . -B build -G Ninja          # configure
cmake --build build                   # build 
cmake --build build --target flash    # build + firmware + run
picocom -b 115200 /dev/ttyACM0        
python tools/run_bench.py
```

# Deployment
packages to install

```shell
sudo pacman -S --needed base-devel git cmake ninja python \
  arm-none-eabi-gcc arm-none-eabi-newlib arm-none-eabi-binutils arm-none-eabi-gdb libusb picocom python-pyserial python-numpy python-pandas python-matplotlib
```
for examples(configs/blinky/freertos)

```shell 
git clone --recurse-submodules https://github.com/raspberrypi/pico-sdk.git
git clone https://github.com/raspberrypi/FreeRTOS-Kernel.git
git clone https://github.com/raspberrypi/pico-examples.git
```

envs:

```shell
export PICO_SDK_PATH=$HOME/pico-sdk
export FREERTOS_KERNEL_PATH=$HOME/FreeRTOS-Kernel
```

