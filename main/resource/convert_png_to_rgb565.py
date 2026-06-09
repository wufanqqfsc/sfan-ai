#!/usr/bin/env python3
"""
Convert PNG image to RGB565 C array for ESP32 LCD display.
"""

import os
import sys
try:
    from PIL import Image
except ImportError:
    print("Installing Pillow...")
    import subprocess
    subprocess.check_call([sys.executable, "-m", "pip", "install", "Pillow", "-q"])
    from PIL import Image

def rgb_to_rgb565(r, g, b):
    """Convert RGB (0-255) to RGB565 (16-bit)."""
    # RGB565: R(5 bits) G(6 bits) B(5 bits)
    r5 = (r >> 3) & 0x1F  # 5 bits
    g6 = (g >> 2) & 0x3F  # 6 bits
    b5 = (b >> 3) & 0x1F  # 5 bits
    return (r5 << 11) | (g6 << 5) | b5

def convert_png_to_c_array(png_path, output_path, target_width=360, target_height=360):
    """Convert PNG to RGB565 C array header file."""
    
    # Load and resize image
    img = Image.open(png_path)
    
    # Convert to RGBA if needed
    if img.mode != 'RGBA':
        img = img.convert('RGBA')
    
    # Resize to target dimensions
    img = img.resize((target_width, target_height), Image.Resampling.LANCZOS)
    
    # Get pixel data
    pixels = img.load()
    
    # Generate C header
    c_code = f"""// Auto-generated RGB565 image data
// Source: {os.path.basename(png_path)}
// Size: {target_width}x{target_height}
// Format: RGB565 (16-bit per pixel)

#ifndef COMPASS_IMAGE_H
#define COMPASS_IMAGE_H

#include <stdint.h>

#define COMPASS_IMG_WIDTH  {target_width}
#define COMPASS_IMG_HEIGHT {target_height}

// RGB565 pixel data (total {target_width * target_height} pixels, {target_width * target_height * 2} bytes)
// Stored in row-major order, each pixel is 16-bit RGB565
static const uint16_t compass_image_data[{target_width * target_height}] = {{
"""

    # Convert pixels to RGB565
    pixel_values = []
    for y in range(target_height):
        for x in range(target_width):
            r, g, b, a = pixels[x, y]
            # Handle transparency - blend with white background if alpha < 255
            if a < 255:
                alpha = a / 255.0
                r = int(r * alpha + 255 * (1 - alpha))
                g = int(g * alpha + 255 * (1 - alpha))
                b = int(b * alpha + 255 * (1 - alpha))
            
            rgb565 = rgb_to_rgb565(r, g, b)
            pixel_values.append(rgb565)
    
    # Write pixel data with formatting
    for i, val in enumerate(pixel_values):
        if i % 12 == 0:
            c_code += "    "
        c_code += f"0x{val:04X}"
        if i < len(pixel_values) - 1:
            c_code += ", "
        if i % 12 == 11:
            c_code += "\n"
    
    c_code += """
};

#endif // COMPASS_IMAGE_H
"""

    # Write output file
    with open(output_path, 'w') as f:
        f.write(c_code)
    
    print(f"Converted {png_path} to {output_path}")
    print(f"Image size: {target_width}x{target_height}")
    print(f"Data size: {target_width * target_height * 2} bytes ({target_width * target_height * 2 / 1024:.1f} KB)")

if __name__ == "__main__":
    # Default paths
    script_dir = os.path.dirname(os.path.abspath(__file__))
    png_path = os.path.join(script_dir, "compass.png")
    output_path = os.path.join(script_dir, "compass_image.h")
    
    # Allow custom paths via command line
    if len(sys.argv) >= 2:
        png_path = sys.argv[1]
    if len(sys.argv) >= 3:
        output_path = sys.argv[2]
    
    convert_png_to_c_array(png_path, output_path)