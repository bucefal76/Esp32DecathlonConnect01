#pragma once

class LedIndicator
{
public:
    /** Creates the indicator without configuring its GPIO pin. */
    LedIndicator();

    /** Signal with 2 blinks connection to the machine */
    void signalTreadmillConnected();
    /** Signal with continuous light that watch is connected */
    void signalWatchConnected();
    /** Signal with no light that watch is disconnected */
    void signalWatchDisconnected();

private:
    bool m_ledState;
};