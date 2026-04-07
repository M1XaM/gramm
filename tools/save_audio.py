'''
1. Upload with "make upload-test-micro"
2. Escape the serial monitor with Ctrl-C
3. Run the python script from src/test/tools/save_audio.py
4. Press the RESET (EN) button on your ESP32 to start the test
5. Wait for the download to complete and the audio file to be saved
'''

import serial
import wave
import sys
import os
import time

PORT = '/dev/ttyUSB0'
BAUD = 115200

# Try to open serial port
try:
    ser = serial.Serial(PORT, BAUD, timeout=1)
except Exception as e:
    print(f"Could not open {PORT}: {e}")
    sys.exit(1)

print(f"Listening to ESP32 microphone on {PORT}...")
print("Please press the RESET (EN) button on your ESP32 to restart the test.")

recording = False
hex_data = ""
dots = 0

while True:
    line_bytes = ser.readline()
    if not line_bytes:
        continue

    line = line_bytes.decode('ascii', errors='ignore').strip()
    if not line:
        continue

    if "---AUDIO_START---" in line:
        print("\n[!] Receiving audio data from ESP32! DO NOT DISCONNECT!")
        recording = True
        hex_data = ""
        dots = 0
    elif "---AUDIO_END---" in line:
        print("\n[!] Download complete! Decoding audio...")
        break
    elif recording:
        hex_data += line
        dots += 1
        if dots % 100 == 0:
            print(".", end="", flush=True) # Show progress
    else:
        print(f"ESP32: {line}")

ser.close()

# Convert hex string to pure binary audio data
if not hex_data:
    print("Error: No audio data received!")
    sys.exit(1)

try:
    audio_bytes = bytes.fromhex(hex_data)
except ValueError as e:
    print("\nFailed to decode HEX. Data might be corrupted:", e)
    sys.exit(1)

out_file = 'recording.wav'

# Save as WAV file so you can listen on your PC
# Setup: 16000 Hz, 16-bit, Mono channel
with wave.open(out_file, 'wb') as wav:
    wav.setnchannels(1)
    wav.setsampwidth(2) # 16-bit = 2 bytes width
    wav.setframerate(16000)
    wav.writeframes(audio_bytes)

print(f"\nSuccess! 5-second audio clip saved to {os.path.abspath(out_file)}")
print("You can now double-click that file on your PC to listen to it.")