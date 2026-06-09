#!/usr/bin/env python3
"""
ESP32 Screen Auto-Capture Receiver
Automatically receives screenshot data from ESP32 over serial port and saves as RAW image.
Device sends screenshots automatically at configured intervals.

Usage:
    python auto_screenshot_receiver.py [serial_port] [output_dir]

    Example:
    python auto_screenshot_receiver.py /dev/cu.usbmodem1101 ./screenshots

The script will automatically:
1. Listen for incoming screenshot data from ESP32
2. Save RAW format files with timestamp
3. Optionally convert to PNG
"""

import sys
import os
import serial
import time
import struct
from datetime import datetime

try:
    from PIL import Image
except ImportError:
    print("Installing Pillow...")
    import subprocess
    subprocess.check_call([sys.executable, "-m", "pip", "install", "Pillow", "-q"])
    from PIL import Image


def rgb565_to_rgb(rgb565):
    """Convert RGB565 (16-bit) to RGB (24-bit)."""
    r = ((rgb565 >> 11) & 0x1F) << 3
    g = ((rgb565 >> 5) & 0x3F) << 2
    b = (rgb565 & 0x1F) << 3
    return (r, g, b)


def create_png_from_raw(raw_file, output_png):
    """Convert RAW RGB565 file to PNG image."""
    try:
        with open(raw_file, 'rb') as f:
            raw_data = f.read()

        # Assuming 360x360 resolution
        width, height = 360, 360

        # RGB565 to RGB conversion
        rgb_data = bytearray()
        for i in range(0, len(raw_data), 2):
            if i + 1 < len(raw_data):
                rgb565 = struct.unpack('>H', raw_data[i:i+2])[0]
                r, g, b = rgb565_to_rgb(rgb565)
                rgb_data.extend([r, g, b])

        # Create and save image
        img = Image.frombytes('RGB', (width, height), bytes(rgb_data))
        img.save(output_png)
        print(f"  PNG saved: {output_png}")
        return True
    except Exception as e:
        print(f"  Error converting to PNG: {e}")
        return False


def receive_screenshot(ser, output_dir):
    """Receive a single screenshot from ESP32 and save as RAW."""
    header = ""
    start_time = time.time()

    # Read header line
    while time.time() - start_time < 10:
        line = ser.readline().decode('utf-8', errors='ignore').strip()
        if line.startswith("SCREENSHOT:"):
            header = line
            break
        elif line:
            print(f"  [DBG] {line}")

    if not header.startswith("SCREENSHOT:"):
        return False

    print(f"  Received header: {header}")

    # Parse header: SCREENSHOT:WIDTHxHEIGHT:SIZE
    parts = header.strip().split(':')
    if len(parts) < 3:
        print("  Error: Invalid header format")
        return False

    dims = parts[1]
    data_size = int(parts[2])
    width, height = map(int, dims.split("x"))

    print(f"  Image: {width}x{height}, {data_size} bytes")

    # Read raw image data
    image_data = bytearray()
    remaining = data_size
    chunk_size = 1024
    read_start = time.time()

    while remaining > 0 and time.time() - read_start < 30:
        if ser.in_waiting > 0:
            chunk = ser.read(min(chunk_size, remaining))
            if chunk:
                image_data.extend(chunk)
                remaining -= len(chunk)
                progress = ((data_size - remaining) / data_size) * 100
                print(f"\r  Progress: {progress:.1f}%", end='', flush=True)
        else:
            time.sleep(0.01)

    print()  # New line after progress

    if remaining > 0:
        print(f"  Warning: Incomplete data, got {data_size - remaining} / {data_size} bytes")

    # Look for END marker
    time.sleep(0.1)
    ser.reset_input_buffer()

    # Generate timestamp filename
    timestamp = datetime.now().strftime("%Y%m%d_%H%M%S_%f")
    raw_file = os.path.join(output_dir, f"screenshot_{timestamp}.raw")
    png_file = os.path.join(output_dir, f"screenshot_{timestamp}.png")

    # Save RAW data
    with open(raw_file, 'wb') as f:
        f.write(image_data)
    print(f"  RAW saved: {raw_file} ({len(image_data)} bytes)")

    # Convert to PNG
    create_png_from_raw(raw_file, png_file)

    return True


def main():
    # Default values
    port = "/dev/cu.usbmodem1101"
    output_dir = "./screenshots"

    # Parse command line arguments
    if len(sys.argv) >= 2:
        port = sys.argv[1]
    if len(sys.argv) >= 3:
        output_dir = sys.argv[2]

    # Create output directory if not exists
    os.makedirs(output_dir, exist_ok=True)

    print("=" * 50)
    print("ESP32 Screen Auto-Capture Receiver")
    print("=" * 50)
    print(f"Serial Port: {port}")
    print(f"Output Directory: {output_dir}")
    print("-" * 50)
    print("Waiting for screenshots from device...")
    print("(Device sends screenshots automatically at configured interval)")
    print("-" * 50)

    # Check if port exists
    if not os.path.exists(port):
        print(f"Error: Serial port {port} not found!")
        print("Available ports:")
        import glob
        for p in sorted(glob.glob('/dev/cu.usb*')) + sorted(glob.glob('/dev/cu.usbmodem*')):
            print(f"  {p}")
        return

    try:
        # Open serial port
        ser = serial.Serial(port, 115200, timeout=1)
        time.sleep(0.5)  # Wait for connection to stabilize
        ser.reset_input_buffer()
        print("Serial connection established.")
        print()

        screenshot_count = 0

        while True:
            try:
                if receive_screenshot(ser, output_dir):
                    screenshot_count += 1
                    print(f"  Screenshot #{screenshot_count} received successfully")
                else:
                    print("  Failed to receive screenshot, continuing to listen...")
            except serial.SerialException as e:
                print(f"Serial error: {e}")
                break
            except KeyboardInterrupt:
                print("\nInterrupted by user")
                break

            print()
            time.sleep(0.5)  # Small delay between captures

        ser.close()
        print(f"\nTotal screenshots received: {screenshot_count}")

    except serial.SerialException as e:
        print(f"Failed to open serial port: {e}")
    except Exception as e:
        print(f"Error: {e}")
        import traceback
        traceback.print_exc()


if __name__ == "__main__":
    main()
