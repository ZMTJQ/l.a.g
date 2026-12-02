#pragma once

void initBoardComm();
void updateBoardComm();

// Primary Arduino
bool sendLightToggle();
bool isToggleAcknowledged();
bool hasToggleTimedOut();

// Secondary Arduino
bool hasToggleRequest();
void acknowledgeToggle();