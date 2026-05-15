.PHONY: all build-main upload-main build-test-button build-test-led build-test-mic build-test-mic-32 build-test-load-cell build-test-ble upload-test-ble build-test-load-ble upload-test-load-ble clean

# Default to compiling the main application
all: build-main

# --- Main Application ---
build-main:
	pio run -e esp32dev_main

upload-main:
	pio run -e esp32dev_main -t upload -t monitor

# --- Tests ---
build-test-button:
	pio run -e esp32dev_test_button -t upload -t monitor

build-test-led:
	pio run -e esp32dev_test_led -t upload -t monitor

build-test-mic:
	pio run -e esp32dev_test_mic -t upload
	python tools/save_audio.py 16000
	@LATEST_WAV=$$(ls -t recording-*.wav | head -n 1); if command -v aplay > /dev/null; then aplay $$LATEST_WAV; else xdg-open $$LATEST_WAV; fi

build-test-mic-32:
	pio run -e esp32dev_test_mic_32 -t upload
	python tools/save_audio.py 32000
	@LATEST_WAV=$$(ls -t recording-*.wav | head -n 1); if command -v aplay > /dev/null; then aplay $$LATEST_WAV; else xdg-open $$LATEST_WAV; fi

build-test-load-cell:
	pio run -e esp32dev_test_load_cell -t upload -t monitor

build-test-ble:
	pio run -e esp32dev_test_ble

upload-test-ble:
	pio run -e esp32dev_test_ble -t upload -t monitor

build-test-load-ble:
	pio run -e esp32dev_test_load_ble

upload-test-load-ble:
	pio run -e esp32dev_test_load_ble -t upload -t monitor

# --- Utilities ---
clean:
	pio run -t clean
