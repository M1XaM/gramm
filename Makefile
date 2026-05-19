.PHONY: all build-main upload-main build-test-button build-test-led build-test-mic build-test-mic-32 build-test-load-cell test-ble test-load-ble clean

# Default to building + uploading the main application
all: upload-main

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
	@python -c "import glob, os, webbrowser, sys; files=sorted(glob.glob('recording-*.wav'), key=os.path.getmtime, reverse=True); f=files[0] if files else None; print(f if f else 'No recording found'); f or sys.exit(1); webbrowser.open('file://' + os.path.abspath(f))"

build-test-mic-32:
	pio run -e esp32dev_test_mic_32 -t upload
	python tools/save_audio.py 32000
	@python -c "import glob, os, webbrowser, sys; files=sorted(glob.glob('recording-*.wav'), key=os.path.getmtime, reverse=True); f=files[0] if files else None; print(f if f else 'No recording found'); f or sys.exit(1); webbrowser.open('file://' + os.path.abspath(f))"

build-test-load-cell:
	pio run -e esp32dev_test_load_cell -t upload -t monitor

test-ble:
	pio run -e esp32dev_test_ble -t upload -t monitor

test-load-ble:
	pio run -e esp32dev_test_load_ble -t upload -t monitor

# --- Utilities ---
clean:
	pio run -t clean
