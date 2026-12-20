/*
  nRF52840 (nice!nano / Feather nRF52840) Interactive VT100 Console
  (SerialFlow IDE Official Example)

  Zero-dependency ANSI/VT100 serial shell over native TinyUSB CDC:
  - Sends `ESC[6n]` DSR probe after USB serial enumerates (verifies Smart Mode)
  - ANSI-colored `nrf52>` prompt and 16-color palette test (`color`)
  - Line editing (Backspace 0x7F / 0x08), Tab prefix completion, Up/Down history
  - Control keys: Ctrl+C (cancel line), Ctrl+L (clear screen)
  - Commands: help, sysinfo, led <on|off|toggle>, color, probe, clear

  Board FQBN: adafruit:nrf52:feather52840
  Open SerialFlow Terminal at 115200 baud and switch to Console mode.
*/

#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include <stdint.h>
#include <string.h>

static const uint32_t kBaudRate = 115200;
static const uint8_t kMaxLine = 96;
static const uint8_t kHistorySize = 8;

static const char *const kCommands[] = {
  "help",
  "sysinfo",
  "led",
  "color",
  "probe",
  "clear"
};
static const uint8_t kCommandCount = sizeof(kCommands) / sizeof(kCommands[0]);

static char s_line[kMaxLine];
static uint8_t s_lineLen = 0;

static char s_history[kHistorySize][kMaxLine];
static uint8_t s_histCount = 0;
static uint8_t s_histWrite = 0;
static int8_t s_histCursor = -1;

static uint8_t s_escState = 0; // 0 = none, 1 = ESC, 2 = CSI
static char s_escBuf[16];
static uint8_t s_escLen = 0;

static bool s_probing = false;
static bool s_smartMode = false;
static uint32_t s_probeStartMs = 0;
static bool s_ledState = false;
static bool s_wasConnected = false;

static void printPrompt() {
  Serial.print("\x1b[1;35mnrf52>\x1b[0m ");
}

static void redrawLine() {
  Serial.print("\r\x1b[2K");
  printPrompt();
  for (uint8_t i = 0; i < s_lineLen; i++) {
    Serial.write(s_line[i]);
  }
}

static void beginProbe() {
  s_probing = true;
  s_smartMode = false;
  s_probeStartMs = millis();
  // Send DSR cursor position request (same probe used by esp_console / linenoise).
  Serial.print("\x1b[6n");
  Serial.flush();
}

static void pushHistory(const char *cmd) {
  if (cmd[0] == '\0') return;
  if (s_histCount > 0) {
    uint8_t lastIdx = (s_histWrite + kHistorySize - 1) % kHistorySize;
    if (strcmp(s_history[lastIdx], cmd) == 0) return;
  }
  strncpy(s_history[s_histWrite], cmd, kMaxLine - 1);
  s_history[s_histWrite][kMaxLine - 1] = '\0';
  s_histWrite = (s_histWrite + 1) % kHistorySize;
  if (s_histCount < kHistorySize) s_histCount++;
}

static const char *historyAt(uint8_t logicalIndex) {
  uint8_t start = (s_histCount < kHistorySize) ? 0 : s_histWrite;
  return s_history[(start + logicalIndex) % kHistorySize];
}

static void executeCommand(char *cmd) {
  while (*cmd == ' ') cmd++;
  size_t len = strlen(cmd);
  while (len > 0 && cmd[len - 1] == ' ') {
    cmd[--len] = '\0';
  }
  if (len == 0) {
    printPrompt();
    return;
  }

  pushHistory(cmd);

  if (strcmp(cmd, "help") == 0) {
    Serial.println("Available commands:");
    Serial.println("  \x1b[36mhelp\x1b[0m                - Show this help");
    Serial.println("  \x1b[36msysinfo\x1b[0m             - Show nRF52840 info, RAM, uptime, VT100 status");
    Serial.println("  \x1b[36mled <on|off|toggle>\x1b[0m - Control onboard LED_BUILTIN");
    Serial.println("  \x1b[36mcolor\x1b[0m               - Print ANSI 16-color palette test");
    Serial.println("  \x1b[36mprobe\x1b[0m               - Re-run ESC[6n] VT100 terminal probe");
    Serial.println("  \x1b[36mclear\x1b[0m               - Clear the VT100 terminal screen");
    printPrompt();
    return;
  }

  if (strcmp(cmd, "sysinfo") == 0) {
    Serial.println("\x1b[1;35m--- SerialFlow nRF52840 VT100 Console ---\x1b[0m");
    Serial.println("Chip:        nRF52840 (ARM Cortex-M4F, TinyUSB CDC)");
    Serial.print("CPU Freq:    ");
    Serial.print(F_CPU / 1000000UL);
    Serial.println(" MHz");
    Serial.print("Free Heap:   ");
    Serial.print(dbgHeapFree());
    Serial.println(" bytes");
    Serial.print("Uptime:      ");
    Serial.print(millis() / 1000.0f, 2);
    Serial.println(" s");
    Serial.print("History:     ");
    Serial.println(s_histCount);
    Serial.print("Smart Mode:  ");
    Serial.println(s_smartMode ? "\x1b[32mVT100 OK\x1b[0m" : "\x1b[33mDumb\x1b[0m");
    printPrompt();
    return;
  }

  if (strncmp(cmd, "led", 3) == 0 && (cmd[3] == '\0' || cmd[3] == ' ')) {
    const char *arg = (cmd[3] == ' ') ? cmd + 4 : "";
    while (*arg == ' ') arg++;
    if (strcmp(arg, "on") == 0) {
      s_ledState = true;
    } else if (strcmp(arg, "off") == 0) {
      s_ledState = false;
    } else if (strcmp(arg, "toggle") == 0) {
      s_ledState = !s_ledState;
    } else {
      Serial.println("\x1b[31mUsage:\x1b[0m led <on|off|toggle>");
      printPrompt();
      return;
    }
    digitalWrite(LED_BUILTIN, s_ledState ? HIGH : LOW);
    Serial.print("LED_BUILTIN -> ");
    Serial.println(s_ledState ? "\x1b[32mHIGH\x1b[0m" : "\x1b[90mLOW\x1b[0m");
    printPrompt();
    return;
  }

  if (strcmp(cmd, "color") == 0) {
    for (int c = 30; c <= 37; c++) {
      Serial.print("\x1b[");
      Serial.print(c);
      Serial.print("m ");
      Serial.print(c);
      Serial.print(" \x1b[0m");
    }
    Serial.println();
    for (int c = 90; c <= 97; c++) {
      Serial.print("\x1b[");
      Serial.print(c);
      Serial.print("m ");
      Serial.print(c);
      Serial.print(" \x1b[0m");
    }
    Serial.println();
    printPrompt();
    return;
  }

  if (strcmp(cmd, "clear") == 0) {
    Serial.print("\x1b[2J\x1b[H");
    printPrompt();
    return;
  }

  if (strcmp(cmd, "probe") == 0) {
    beginProbe();
    return;
  }

  Serial.print("\x1b[31mUnknown command:\x1b[0m ");
  Serial.println(cmd);
  printPrompt();
}

static void handleTab() {
  if (s_lineLen == 0) return;
  s_line[s_lineLen] = '\0';
  uint8_t matches = 0;
  int8_t firstMatch = -1;
  for (uint8_t i = 0; i < kCommandCount; i++) {
    if (strncmp(kCommands[i], s_line, s_lineLen) == 0) {
      if (firstMatch < 0) firstMatch = i;
      matches++;
    }
  }
  if (matches == 1 && firstMatch >= 0) {
    const char *full = kCommands[firstMatch];
    size_t fullLen = strlen(full);
    while (s_lineLen < fullLen && s_lineLen < kMaxLine - 1) {
      char c = full[s_lineLen++];
      s_line[s_lineLen - 1] = c;
      Serial.write(c);
    }
  } else if (matches > 1) {
    Serial.println();
    for (uint8_t i = 0; i < kCommandCount; i++) {
      if (strncmp(kCommands[i], s_line, s_lineLen) == 0) {
        Serial.print(kCommands[i]);
        Serial.print("  ");
      }
    }
    Serial.println();
    redrawLine();
  }
}

static void handleCsi(char finalChar) {
  if (finalChar == 'R') {
    if (s_probing) {
      s_probing = false;
      s_smartMode = true;
      Serial.println();
      Serial.println("\x1b[1;35mSerialFlow nRF52840 VT100 Console\x1b[0m \x1b[32m(Smart Mode OK)\x1b[0m");
      Serial.println("Type \x1b[1mhelp\x1b[0m, \x1b[1msysinfo\x1b[0m, \x1b[1mTab\x1b[0m to complete, \x1b[1mUp/Down\x1b[0m for history.");
      printPrompt();
    }
    return;
  }
  if (finalChar == 'A') {
    if (s_histCount == 0) return;
    if (s_histCursor < 0) {
      s_histCursor = s_histCount - 1;
    } else if (s_histCursor > 0) {
      s_histCursor--;
    }
    strncpy(s_line, historyAt((uint8_t)s_histCursor), kMaxLine - 1);
    s_line[kMaxLine - 1] = '\0';
    s_lineLen = strlen(s_line);
    redrawLine();
  } else if (finalChar == 'B') {
    if (s_histCount == 0 || s_histCursor < 0) return;
    if (s_histCursor < s_histCount - 1) {
      s_histCursor++;
      strncpy(s_line, historyAt((uint8_t)s_histCursor), kMaxLine - 1);
      s_line[kMaxLine - 1] = '\0';
      s_lineLen = strlen(s_line);
    } else {
      s_histCursor = -1;
      s_lineLen = 0;
    }
    redrawLine();
  }
}

static void processByte(uint8_t b) {
  if (s_escState == 1) {
    if (b == '[') {
      s_escState = 2;
      s_escLen = 0;
    } else {
      s_escState = 0;
    }
    return;
  }
  if (s_escState == 2) {
    if (b >= 0x40 && b <= 0x7E) {
      s_escBuf[s_escLen] = '\0';
      s_escState = 0;
      handleCsi((char)b);
    } else if (s_escLen < sizeof(s_escBuf) - 1) {
      s_escBuf[s_escLen++] = (char)b;
    } else {
      s_escState = 0;
    }
    return;
  }

  if (b == 0x1B) {
    s_escState = 1;
    return;
  }
  if (b == 0x03) {
    s_lineLen = 0;
    s_histCursor = -1;
    Serial.println("^C");
    printPrompt();
    return;
  }
  if (b == 0x0C) {
    Serial.print("\x1b[2J\x1b[H");
    printPrompt();
    for (uint8_t i = 0; i < s_lineLen; i++) Serial.write(s_line[i]);
    return;
  }
  if (b == '\t') {
    handleTab();
    return;
  }
  if (b == 0x7F || b == 0x08) {
    if (s_lineLen > 0) {
      s_lineLen--;
      Serial.print("\b \b");
    }
    return;
  }
  if (b == '\r' || b == '\n') {
    s_line[s_lineLen] = '\0';
    Serial.println();
    s_histCursor = -1;
    executeCommand(s_line);
    s_lineLen = 0;
    return;
  }
  if (b >= 0x20 && b < 0x7F && s_lineLen < kMaxLine - 1) {
    s_line[s_lineLen++] = (char)b;
    Serial.write(b);
  }
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);
  Serial.begin(kBaudRate);
}

void loop() {
  bool connected = (bool)Serial;
  if (connected && !s_wasConnected) {
    // Wait briefly for terminal view to attach, then send ESC[6n] probe.
    delay(200);
    s_lineLen = 0;
    s_escState = 0;
    s_histCursor = -1;
    beginProbe();
  }
  s_wasConnected = connected;

  while (Serial.available() > 0) {
    processByte((uint8_t)Serial.read());
  }

  if (s_probing && (millis() - s_probeStartMs) >= 500UL) {
    s_probing = false;
    Serial.println();
    Serial.println("\x1b[33mNo ESC[6n] reply (Dumb Mode). Switch to Console and run 'probe'.\x1b[0m");
    printPrompt();
  }
}
