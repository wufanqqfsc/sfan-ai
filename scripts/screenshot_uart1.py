#!/usr/bin/env python3
import serial
import sys
from PIL import Image

def main():
    if len(sys.argv) > 1:
        port = sys.argv[1]
    else:
        port = '/dev/cu.usbmodem1101'  # Default port for ESP32-S3 USB CDC
    
    baud_rate = 115200
    
    try:
        print(f"Connecting to {port} at {baud_rate} baud...")
        ser = serial.Serial(port, baud_rate, timeout=10)
        print(f"Connected to {port}")
        
        # Wait for device to be ready
        print("Waiting for device to be ready...")
        import time
        time.sleep(2)
        
        # Send screenshot command
        print("Sending screenshot command...")
        ser.write(b'screenshot\n')
        ser.flush()
        
        print("Waiting for response...")
        
        # Read response line by line until we get the screenshot header
        while True:
            line = ser.readline().decode('utf-8', errors='ignore').strip()
            if line.startswith("SCREENSHOT:"):
                print(f"Received header: {line}")
                break
            elif line:
                print(f"Received: {line}")
        
        # Parse header
        parts = line.split(":")
        if len(parts) >= 3:
            dims = parts[1]
            data_size = int(parts[2])
            width, height = map(int, dims.split("x"))
            
            print(f"Receiving {width}x{height} image ({data_size} bytes)...")
            
            # Read raw image data
            image_data = bytearray()
            remaining = data_size
            chunk_size = 1024
            
            while remaining > 0:
                chunk = ser.read(min(chunk_size, remaining))
                if not chunk:
                    print("Timeout waiting for data!")
                    break
                image_data.extend(chunk)
                remaining -= len(chunk)
                progress = ((data_size - remaining) / data_size) * 100
                print(f"\rProgress: {progress:.1f}%", end='')
            
            print("\nData received.")
            
            # Check for END marker
            end_marker = ser.read(100)
            if b'END' in end_marker:
                print("Received END marker.")
            else:
                print(f"Missing END marker. Got: {end_marker}")
            
            # Save raw data
            with open("screenshot.raw", 'wb') as f:
                f.write(image_data)
            print("Raw data saved to screenshot.raw")
            
            # Convert to PNG
            try:
                # RGB565 to RGB conversion
                rgb_data = bytearray()
                for i in range(0, len(image_data), 2):
                    rgb565 = (image_data[i+1] << 8) | image_data[i]
                    r = ((rgb565 >> 11) & 0x1F) << 3
                    g = ((rgb565 >> 5) & 0x3F) << 2
                    b = (rgb565 & 0x1F) << 3
                    rgb_data.extend([r, g, b])
                
                img = Image.frombytes('RGB', (width, height), bytes(rgb_data))
                img.save("screenshot.png")
                print("PNG image saved to screenshot.png")
                
                # Show image info
                print(f"Image size: {width}x{height}")
                print(f"File size: {len(image_data)} bytes (raw), PNG saved successfully")
                
            except Exception as e:
                print(f"Error converting to PNG: {e}")
                import traceback
                traceback.print_exc()
        else:
            print("Invalid header format")
        
        ser.close()
        
    except serial.SerialException as e:
        print(f"Error: {e}")
        print("Please check the port and try again.")
        print(f"Available ports may include:")
        print(f"  /dev/cu.usbmodem1101 (USB CDC - console)")

if __name__ == "__main__":
    main()
