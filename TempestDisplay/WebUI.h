#pragma once

// Settings web page, served by the display itself on port 80.
// Address: http://tempestknob.local or the IP shown on screen 3.

#define WEB_HOSTNAME "tempestknob"

void webStart();     // call each time Wi-Fi connects
bool webHandle();    // call from loop(); true if a setting changed
