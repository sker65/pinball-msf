#pragma once
#include "protocol.h"

// Eine Warteschlange für alle Befehlsquellen (I2C, Web, Serial).
// Abgearbeitet wird nur in loop(), damit die Lichtshow nie gleichzeitig
// aus zwei Tasks verändert wird.
void cmdBegin();
bool cmdSubmit(const Cmd& c);  // false = Warteschlange voll
bool cmdReceive(Cmd& c);

// die letzten Befehle für Web-Oberfläche und Serial
struct CmdLogEntry {
  uint32_t ms;
  Cmd cmd;
};
#define CMD_LOG_SIZE 32
void cmdLog(const Cmd& c, uint32_t now);
// i = 0 ist der neueste Eintrag; false, wenn es ihn nicht gibt
bool cmdLogGet(int i, CmdLogEntry& e);
uint32_t cmdDropped();

// "1 2" -> SCENE 2, "2 0x07 5" -> FX 7, 500 ms. Zahlen dezimal oder 0x..
bool cmdParse(const char* line, CmdSource src, Cmd& out);
