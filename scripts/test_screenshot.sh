#!/bin/bash
# Test screenshot functionality by sending command to ESP32

PORT="/dev/cu.usbmodem1101"
OUTPUT="screenshot_test.png"

echo "Testing screenshot capture..."
echo "Port: $PORT"
echo "Output: $OUTPUT"
echo ""

# Open serial port and send screenshot command
{
    echo "screenshot"
    sleep 5
} | python3 scripts/screenshot_receiver.py "$PORT" "$OUTPUT"

if [ -f "$OUTPUT" ]; then
    echo ""
    echo "SUCCESS: Screenshot saved to $OUTPUT"
    ls -lh "$OUTPUT"
else
    echo ""
    echo "ERROR: Screenshot not saved"
fi