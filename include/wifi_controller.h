#pragma once

bool initWiFi();
bool isWiFiConnected();
void updateWiFi();

bool getLightState(bool &isOn);
bool setLightState(bool isOn);
bool toggleLight();