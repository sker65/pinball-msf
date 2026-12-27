#pragma once
#include <stdint.h>

// Pintest für die LED-Datenleitung: GPIO10 wird ein normaler Ausgang und
// wechselt jede Sekunde zwischen 3,3 V und 0 V (mit dem Multimeter messbar).
// Nur über die Weboberfläche bzw. Reg 0x10 einschaltbar. Ausschalten oder
// Zeitablauf startet den C3 neu, damit die LED-Ausgabe sauber wieder anläuft.
void pinTestSet(bool on, uint32_t now);
bool pinTestActive();
bool pinTestLevel();
void pinTestUpdate(uint32_t now);
