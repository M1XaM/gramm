PIO ?= $(shell command -v pio 2> /dev/null || echo ~/.platformio/penv/bin/pio)

.PHONY: all build-main upload-main build-test-button upload-test-button build-test-led upload-test-led build-test-mic upload-test-mic clean

# Default to compiling the main application
all: build-main

# --- Main Application ---
build-main:
	$(PIO) run -e esp32dev_main

upload-main:
	$(PIO) run -e esp32dev_main -t upload -t monitor

# --- Tests ---
build-test-button:
	$(PIO) run -e esp32dev_test_button

upload-test-button:
	$(PIO) run -e esp32dev_test_button -t upload -t monitor

build-test-led:
	$(PIO) run -e esp32dev_test_led

upload-test-led:
	$(PIO) run -e esp32dev_test_led -t upload -t monitor

build-test-mic:
	$(PIO) run -e esp32dev_test_mic

upload-test-mic:
	$(PIO) run -e esp32dev_test_mic -t upload -t monitor

# --- Utilities ---
clean:
	$(PIO) run -t clean
