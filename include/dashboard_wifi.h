#ifndef DASHBOARD_WIFI_H
#define DASHBOARD_WIFI_H

void initWiFi();
void updateWiFi();

bool isWiFiConnected();
bool isTimeSynchronized();

void reconnectWiFi();
void synchronizeTime();

#endif