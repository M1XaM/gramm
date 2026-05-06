PIO ?= $(shell command -v pio 2> /dev/null || echo ~/.platformio/penv/bin/pio)

.PHONY: all build-main build-test-button build-test-led build-test-mic build-test-mic-32 build-test-load-cell build-test-ble build-test-model clean

# Default to compiling the main application
all: build-main

# --- Main Application ---
build-main:
	$(PIO) run -e esp32dev_main -t upload -t monitor

# --- Tests ---
build-test-button:
	$(PIO) run -e esp32dev_test_button -t upload -t monitor

build-test-led:
	$(PIO) run -e esp32dev_test_led -t upload -t monitor

build-test-mic:
	$(PIO) run -e esp32dev_test_mic -t upload
	python3 tools/save_audio.py 16000
	@LATEST_WAV=$$(ls -t recording-*.wav | head -n 1); if command -v aplay > /dev/null; then aplay $$LATEST_WAV; else xdg-open $$LATEST_WAV; fi

build-test-mic-32:
	$(PIO) run -e esp32dev_test_mic_32 -t upload
	python3 tools/save_audio.py 32000
	@LATEST_WAV=$$(ls -t recording-*.wav | head -n 1); if command -v aplay > /dev/null; then aplay $$LATEST_WAV; else xdg-open $$LATEST_WAV; fi

build-test-load-cell:
	$(PIO) run -e esp32dev_test_load_cell -t upload -t monitor

build-test-ble:
	$(PIO) run -e esp32dev_test_ble -t upload -t monitor

build-test-model:
	$(PIO) run -e esp32dev_test_model -t upload -t monitor

# --- Utilities ---
clean:
	$(PIO) run -t clean
