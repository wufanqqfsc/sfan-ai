#!/bin/bash

print_info() {
    echo -e "\033[1;34m[INFO] $1\033[0m"
}

print_success() {
    echo -e "\033[1;32m[SUCCESS] $1\033[0m"
}

print_error() {
    echo -e "\033[1;31m[ERROR] $1\033[0m"
}

print_info "Building and flashing sfan_ai..."

if [ -z "$IDF_PATH" ]; then
    IDF_PATH="$HOME/.espressif/v5.5.4/esp-idf"
    export IDF_PATH
fi

if [ ! -f "$IDF_PATH/tools/idf.py" ]; then
    print_error "ESP-IDF not found at $IDF_PATH"
    exit 1
fi

export PATH="$HOME/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin:$PATH"
export PATH="$HOME/.espressif/python_env/idf5.5_py3.14_env/bin:$PATH"

if [ -f "$IDF_PATH/export.sh" ]; then
    source "$IDF_PATH/export.sh" > /dev/null 2>&1
else
    print_error "ESP-IDF export script not found"
    exit 1
fi

cd "$(dirname "$0")"

print_info "Building..."
python3 "$IDF_PATH/tools/idf.py" build

if [ $? -ne 0 ]; then
    print_error "Build failed!"
    exit 1
fi
print_success "Build completed!"

DEVICE=$(ls /dev/cu.usbmodem* 2>/dev/null | head -1)

if [ -z "$DEVICE" ]; then
    print_error "No ESP32 device found!"
    print_info "Please connect the device and try again"
    exit 1
fi

print_success "Found device: $DEVICE"

print_info "Flashing firmware..."
python3 "$IDF_PATH/tools/idf.py" -p "$DEVICE" flash

if [ $? -eq 0 ]; then
    print_success "Flash completed successfully!"
    print_info "Starting monitor (Ctrl+] to exit)..."
    python3 "$IDF_PATH/tools/idf.py" -p "$DEVICE" monitor
else
    print_error "Flash failed!"
    exit 1
fi

