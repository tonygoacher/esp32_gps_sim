#pragma once

class WifiTimeSync
{
public:
    // Initialise the onboard LED and keep it updated to reflect Wi-Fi status.
    void beginStatusLed();
    void updateStatusLed();

    // Connects to the configured Wi-Fi network, starts SNTP and waits for a
    // valid UTC time. Returns false on timeout; caller may retry.
    bool connectAndSync();

private:
    bool statusLedInitialised = false;
    bool lastWifiConnected = false;
};
