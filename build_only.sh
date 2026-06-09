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

print_info "Starting sfan_ai build only..."

if [ -z "$IDF_PATH" ]; then
    print_info "Trying to find ESP-IDF..."
    IDF_PATH="$HOME/.espressif/v5.5.4/esp-idf"
    export IDF_PATH
    print_info "Using IDF_PATH: $IDF_PATH"
fi

if [ ! -f "$IDF_PATH/tools/idf.py" ]; then
    print_error "ESP-IDF not found at $IDF_PATH"
    exit 1
fi

export PATH="$HOME/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin:$PATH"
export PATH="$HOME/.espressif/python_env/idf5.5_py3.14_env/bin:$PATH"

if [ -f "$IDF_PATH/export.sh" ]; then
    print_info "Sourcing ESP-IDF export script..."
    source "$IDF_PATH/export.sh" > /dev/null 2>&1
else
    print_error "ESP-IDF export script not found at $IDF_PATH/export.sh"
    exit 1
fi

cd "$(dirname "$0")"

print_info "Building sfan_ai..."
python3 "$IDF_PATH/tools/idf.py" build

if [ $? -eq 0 ]; then
    print_success "Build completed successfully!"
else
    print_error "Build failed!"
    exit 1
fi

