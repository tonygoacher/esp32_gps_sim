#pragma once

class WifiTimeSync
{
public:
    // Connects to the configured Wi-Fi network, starts SNTP and waits for a
    // valid UTC time. Returns false on timeout; caller may retry.
    bool connectAndSync();
};
