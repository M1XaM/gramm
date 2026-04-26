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
lines_received = 0
expected_lines = 0

try:
    while True:
        try:
            line_bytes = ser.readline()
        except OSError:
            break
            
        if not line_bytes:
            continue

        line = line_bytes.decode('ascii', errors='ignore').strip()
        if not line:
            continue

        if "---AUDIO_START---" in line:
            print("\n[!] Receiving audio data from ESP32! DO NOT DISCONNECT!")
            recording = True
            hex_data = ""
            lines_received = 0
        elif "---AUDIO_END---" in line:
            print("\n\n[!] Download complete! Decoding audio...")
            break
        elif recording:
            hex_data += line
            lines_received += 1
            if expected_lines > 0:
                percent = min(100, int(lines_received / expected_lines * 100))
                bar_len = 40
                filled = int(bar_len * lines_received / expected_lines)
                bar = '=' * filled + '-' * (bar_len - filled)
                sys.stdout.write(f"\rDownloading: [{bar}] {percent}% ({lines_received}/{expected_lines} lines)")
                sys.stdout.flush()
            else:
                sys.stdout.write(f"\rDownloading: {lines_received} lines received...")
                sys.stdout.flush()
        else:
            if "Allocating recording memory (" in line:
                try:
                    # Parse expected bytes from "Allocating recording memory (XXX bytes)..."
                    expected_bytes = int(line.split("(")[1].split(" bytes)")[0])
                    expected_lines = expected_bytes // 32
                except:
                    pass
            print(f"ESP32: {line}")

except KeyboardInterrupt:
    print("\n\n[!] Download interrupted by user. Saving whatever we have so far...")

finally:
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

import hashlib
time_hash = hashlib.md5(str(time.time()).encode()).hexdigest()[:4]
out_file = f'recording-{time_hash}.wav'

sample_rate = 16000
if len(sys.argv) > 1:
    try:
        sample_rate = int(sys.argv[1])
    except ValueError:
        pass

# Save as WAV file so you can listen on your PC
with wave.open(out_file, 'wb') as wav:
    wav.setnchannels(1)
    wav.setsampwidth(2) # 16-bit = 2 bytes width
    wav.setframerate(sample_rate)
    wav.writeframes(audio_bytes)

print(f"\nSuccess! Audio clip saved to {os.path.abspath(out_file)}")
print("You can now double-click that file on your PC to listen to it.")