#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

/*
    This class uses an LED connected to the D2 pin to signal machine and watch
    connectivity.

    The LED behavior depends on the treadmill and watch connection states:
    - Neither connected: The LED is off.
    - Treadmill connected, watch disconnected: The LED blinks.
    - Watch connected: The LED remains continuously lit.
    - Treadmill connection changes while the watch is connected: The LED blinks
      five times.
*/
class LedIndicator
{
public:
    /** Creates the indicator without configuring its GPIO pin. */
    LedIndicator();

    /** Signal with blinks connection to the machine */
    void signalTreadmillConnected();
    /** If we blinking to show that we are connected to the machine then stop blinking */
    void signalTreadmillDisconnected();
    /** Signal with continuous light that watch is connected */
    void signalWatchConnected();
    /** Signal with no light that watch is disconnected */
    void signalWatchDisconnected();

private:
    static void ledThread(void *parameters);
    // Set the flag if treadmill is connected
    bool m_treadmillIsConnected;
    // Set the flag if the watch is connected
    bool m_watchIsConnected;

    // Handle to the LED blinking task
    TaskHandle_t m_threadHandle;
};