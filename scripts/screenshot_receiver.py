#!/usr/bin/env python3
"""
ESP32 Screen Capture Receiver
Receives screenshot data from ESP32 over serial port and saves as PNG image.

Usage:
    python screenshot_receiver.py [serial_port] [output_file.png]
    
    Example:
    python screenshot_receiver.py /dev/cu.usbmodem1101 screenshot.png
"""

import sys
import serial
import time
import os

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

def receive_screenshot(port, output_file):
    """Receive screenshot from ESP32 and save as PNG."""
    
    print(f"Opening serial port: {port}")
    
    try:
        # Open serial port with timeout
        ser = serial.Serial(port, 115200, timeout=10)
        time.sleep(0.5)  # Wait for connection to stabilize
        
        # Clear any existing data
        ser.reset_input_buffer()
        ser.reset_output_buffer()
        
        # Send screenshot command
        print("Sending screenshot command...")
        ser.write(b"screenshot\n")
        ser.flush()
        time.sleep(0.5)
        
        # Read response
        print("Waiting for response...")
        
        # Read line by line
        header = ""
        while True:
            line = ser.readline().decode('utf-8', errors='ignore').strip()
            print(f"Received: {line}")
            
            if line.startswith("SCREENSHOT_START"):
                header = line
                break
            elif line.startswith("ERROR"):
                print(f"Error from device: {line}")
                ser.close()
                return False
            elif line:  # Other debug output
                pass
                
        # Parse header
        if not header.startswith("SCREENSHOT_START"):
            print(f"Error: Invalid header: {header}")
            ser.close()
            return False
            
        # Parse dimensions
        parts = header.split()
        if len(parts) < 4:
            print("Error: Invalid header format")
            ser.close()
            return False
            
        width = int(parts[1])
        height = int(parts[2])
        bytes_per_pixel = int(parts[3])
        
        print(f"Image dimensions: {width}x{height}, {bytes_per_pixel} bytes per pixel")
        
        # Calculate expected size
        expected_size = width * height * bytes_per_pixel
        print(f"Expected size: {expected_size} bytes")
        
        # Read image data
        print("Reading image data...")
        image_data = b""
        received = 0
        
        while received < expected_size:
            chunk = ser.read(min(1024, expected_size - received))
            if not chunk:
                print("Timeout waiting for data")
                break
            image_data += chunk
            received += len(chunk)
            print(f"Progress: {received}/{expected_size} bytes ({received*100//expected_size}%)")
            
        actual_size = len(image_data)
        print(f"Received size: {actual_size} bytes")
        
        if actual_size != expected_size:
            print(f"Warning: Data size mismatch! Expected {expected_size}, got {actual_size}")
            
        # Read footer
        footer = ser.readline().decode('utf-8', errors='ignore').strip()
        print(f"Footer: {footer}")
            
        # Convert RGB565 to RGB
        print("Converting RGB565 to RGB...")
        rgb_data = bytearray()
        
        for i in range(0, len(image_data), 2):
            if i + 1 < len(image_data):
                rgb565 = (image_data[i] << 8) | image_data[i + 1]
                r, g, b = rgb565_to_rgb(rgb565)
                rgb_data.extend([r, g, b])
            
        # Create image
        print(f"Creating image {width}x{height}...")
        img = Image.frombytes('RGB', (width, height), bytes(rgb_data))
        
        # Save to file
        img.save(output_file)
        print(f"Screenshot saved to: {output_file}")
        
        ser.close()
        return True
        
    except serial.SerialException as e:
        print(f"Serial error: {e}")
        return False
    except Exception as e:
        print(f"Error: {e}")
        import traceback
        traceback.print_exc()
        return False

def main():
    # Default values
    port = "/dev/cu.usbmodem1101"
    output_file = "screenshot.png"
    
    # Parse command line arguments
    if len(sys.argv) >= 2:
        port = sys.argv[1]
    if len(sys.argv) >= 3:
        output_file = sys.argv[2]
        
    print("=" * 50)
    print("ESP32 Screen Capture Receiver")
    print("=" * 50)
    print(f"Serial Port: {port}")
    print(f"Output File: {output_file}")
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
        success = receive_screenshot(port, output_file)
        if success:
            print("-" * 50)
            print("SUCCESS: Screenshot captured and saved!")
        else:
            print("-" * 50)
            print("ERROR: Failed to capture screenshot")
            
    except Exception as e:
        print(f"Error: {e}")
        import traceback
        traceback.print_exc()

if __name__ == "__main__":
    main()
