#include "commands.h"
#include <Arduino.h>
#include <stdlib.h>

static QueueHandle_t queue;
static volatile uint32_t dropped = 0;
static CmdLogEntry logBuf[CMD_LOG_SIZE];
static int logHead = 0, logCount = 0;

void cmdBegin() { queue = xQueueCreate(32, sizeof(Cmd)); }

bool cmdSubmit(const Cmd& c) {
  if (xQueueSend(queue, &c, 0) == pdTRUE) return true;
  dropped = dropped + 1;
  return false;
}

bool cmdReceive(Cmd& c) { return xQueueReceive(queue, &c, 0) == pdTRUE; }

void cmdLog(const Cmd& c, uint32_t now) {
  logBuf[logHead] = {now, c};
  logHead = (logHead + 1) % CMD_LOG_SIZE;
  if (logCount < CMD_LOG_SIZE) logCount++;
}

bool cmdLogGet(int i, CmdLogEntry& e) {
  if (i < 0 || i >= logCount) return false;
  e = logBuf[(logHead - 1 - i + CMD_LOG_SIZE) % CMD_LOG_SIZE];
  return true;
}

uint32_t cmdDropped() { return dropped; }

bool cmdParse(const char* line, CmdSource src, Cmd& out) {
  char* end;
  long v[3];
  int n = 0;
  const char* p = line;
  while (n < 3) {
    while (*p == ' ' || *p == ',' || *p == '\t') p++;
    if (!*p) break;
    v[n] = strtol(p, &end, 0);
    if (end == p) return false;
    n++;
    p = end;
  }
  if (n < 2) return false;
  out.reg = v[0] & 0xFF;
  out.val = (v[1] & 0xFF) | (n == 3 ? (v[2] & 0xFF) << 8 : 0);
  out.len = n;
  out.src = src;
  return true;
}
