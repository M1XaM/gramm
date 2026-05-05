
- The device powers up and stays in HOME state. It cannot switch to any other state while the weights on Empty, Cup, and Full are set up. This can be done only from the mobile app, after connecting to the device.



- If the button is pressed for 3 seconds, Bluetooth discovery mode is activated for 20 seconds, with LED lights as feedback. The mobile app should connect to the device in this time window. After connecting, the discovery mode with its LED feedback is turned off immediately.



- Mobile app sets the weights for Empty, Cup, and Full (by putting actual objects on the weight sensor and pressing the buttons in the app). After this setup, the device can easily move from one state to another. If the user wants to reset the weights, he presses the Reset button in the mobile app, which removes all the weight values on the device, and from the beginning, it waits for the three values to be set up. In case the cup is removed from the weight sensor, the device still stays in the HOME state, as well as when the cup is put back. Make sure the phone syncs the time with the device.



- When the toothbrush is lifted, the device is moving to the LIFTED state. The ML model (src/model.tflite) is loaded and starts to record 250-ms time windows one after another and save them (this implies the model must process one chunk of 250 ms in less than 250 ms). While the next record data is being recorded, the current one is being processed to determine if to increase the timer. The device uses a DMA (Direct Memory Access) controller to move the audio data from the MEMS microphone into the 8 kB buffers. On device startup, a chunk of Static Buffer is allocated to the model and both 8 kB buffers for audio data, to avoid fragmentation. This process ends only when the toothbrush is put back on the weight sensor. Then the device moves from LIFTED to FINISHES state, in which data is passed to the mobile app (if available) or saved in device storage (for 7 days, the older ones are deleted).



- If the mobile app disconnects from the device, it starts to make Directed Advertising (instead of general Advertising mode), and sends the signal to the memorized MAC address of the mobile device every 2 seconds for reconnection to the phone.



- Every step and state has a clear logging in the terminal, and a usable feedback through the LED. In the logs will also be displayed the current level of RAM and storage usage. In the same way, the mobile app will display raw data it receives from the device in a special dev section.



Prompt: Make sure the flow works fine, and all steps, requirements and constraints are followed. Make sure there are no memory leaks or any other unhandled edge cases. Make sure any possible errors are logged and stop the program gracefully.