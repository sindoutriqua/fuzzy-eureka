/*
  ESP32-S3 Interactive esp_console (SerialFlow IDE Official Example)

  Runs the real ESP-IDF `esp_console` + `linenoise` REPL over UART0 (the
  CH34x / CP2102 / UART bridge port on your ESP32-S3 board).

  IMPORTANT for ESP32-S3:
  - Do NOT call `Serial.begin()` or `Serial.println()` when using
    `esp_console_new_repl_uart()`, because the console installs its own VFS
    UART driver on UART0. Use `printf()` + `fflush(stdout)` instead.
  - Connect SerialFlow Terminal to the UART/CH34x port at 115200 baud and
    switch to Console mode (or tap the auto-detected Console banner).
    If the board booted before Console mode was opened, tap DTR/RTS or press
    RESET (or type `Ctrl+D` / send reset) so `linenoiseProbe()` receives the
    VT100 `ESC[6n]` cursor position reply and enables Smart Mode (Tab
    completion, arrow-key history, and line editing).

  Board FQBN: esp32:esp32:esp32s3
*/

#include <Arduino.h>
#include <WiFi.h>
#include <stdio.h>
#include <string.h>

#include "argtable3/argtable3.h"
#include "esp_chip_info.h"
#include "esp_console.h"
#include "esp_flash.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "linenoise/linenoise.h"

#if !defined(CONFIG_IDF_TARGET_ESP32) && !defined(CONFIG_IDF_TARGET_ESP32S2) && \
    !defined(CONFIG_IDF_TARGET_ESP32S3) && !defined(CONFIG_IDF_TARGET_ESP32C3) && \
    !defined(CONFIG_IDF_TARGET_ESP32C6) && !defined(CONFIG_IDF_TARGET_ESP32H2) && \
    !defined(CONFIG_IDF_TARGET_ESP32C5)
#error "This example requires an ESP32 family board with esp_console support."
#endif

static esp_console_repl_t *s_repl = NULL;

// Built-in LED pin fallback for common ESP32-S3 devkits (adjust if needed).
#ifdef LED_BUILTIN
static const int kLedPin = LED_BUILTIN;
#else
static const int kLedPin = 2;
#endif
static bool s_led_state = false;

static int cmd_sysinfo(int argc, char **argv) {
  (void)argc;
  (void)argv;
  esp_chip_info_t info;
  esp_chip_info(&info);
  uint32_t flash_size = 0;
  esp_flash_get_size(NULL, &flash_size);

  printf("\x1b[1;36m--- SerialFlow ESP32 esp_console ---\x1b[0m\r\n");
  printf("Chip:        %s (rev v%d.%d, %d core%s)\r\n",
         CONFIG_IDF_TARGET,
         info.revision / 100,
         info.revision % 100,
         info.cores,
         info.cores > 1 ? "s" : "");
  printf("CPU Freq:    %lu MHz\r\n", (unsigned long)getCpuFrequencyMhz());
  printf("Flash Size:  %lu MB\r\n", (unsigned long)(flash_size / (1024 * 1024)));
  printf("Free Heap:   %lu bytes\r\n", (unsigned long)esp_get_free_heap_size());
  printf("Min Heap:    %lu bytes\r\n", (unsigned long)esp_get_minimum_free_heap_size());
  printf("Uptime:      %.2f s\r\n", (double)esp_timer_get_time() / 1000000.0);
  printf("Smart Mode:  %s\r\n", linenoiseIsDumbMode() ? "\x1b[33mDumb\x1b[0m" : "\x1b[32mVT100 OK\x1b[0m");
  fflush(stdout);
  return 0;
}

static int cmd_color(int argc, char **argv) {
  (void)argc;
  (void)argv;
  for (int c = 30; c <= 37; c++) {
    printf("\x1b[%dm %d \x1b[0m", c, c);
  }
  printf("\r\n");
  for (int c = 90; c <= 97; c++) {
    printf("\x1b[%dm %d \x1b[0m", c, c);
  }
  printf("\r\n");
  fflush(stdout);
  return 0;
}

static struct {
  struct arg_str *state;
  struct arg_end *end;
} s_led_args;

static int cmd_led(int argc, char **argv) {
  int nerrors = arg_parse(argc, argv, (void **)&s_led_args);
  if (nerrors != 0) {
    arg_print_errors(stderr, s_led_args.end, argv[0]);
    return 1;
  }

  const char *mode = s_led_args.state->sval[0];
  if (strcmp(mode, "on") == 0) {
    s_led_state = true;
  } else if (strcmp(mode, "off") == 0) {
    s_led_state = false;
  } else if (strcmp(mode, "toggle") == 0) {
    s_led_state = !s_led_state;
  } else {
    printf("\x1b[31mUsage:\x1b[0m led <on|off|toggle>\r\n");
    fflush(stdout);
    return 1;
  }

  pinMode(kLedPin, OUTPUT);
  digitalWrite(kLedPin, s_led_state ? HIGH : LOW);
  printf("GPIO %d -> %s\r\n", kLedPin, s_led_state ? "\x1b[32mHIGH\x1b[0m" : "\x1b[90mLOW\x1b[0m");
  fflush(stdout);
  return 0;
}

static int cmd_wifi_scan(int argc, char **argv) {
  (void)argc;
  (void)argv;
  printf("Scanning Wi-Fi networks...\r\n");
  fflush(stdout);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  int n = WiFi.scanNetworks();
  if (n <= 0) {
    printf("No networks found.\r\n");
    fflush(stdout);
    return 0;
  }

  printf("%-4s %-32s %6s %s\r\n", "#", "SSID", "RSSI", "CH");
  for (int i = 0; i < n; i++) {
    int rssi = WiFi.RSSI(i);
    const char *color = (rssi >= -60) ? "\x1b[32m" : (rssi >= -75) ? "\x1b[33m" : "\x1b[31m";
    printf("%-4d %-32.32s %s%4d dB\x1b[0m %2ld\r\n",
           i + 1,
           WiFi.SSID(i).c_str(),
           color,
           rssi,
           (long)WiFi.channel(i));
  }
  WiFi.scanDelete();
  fflush(stdout);
  return 0;
}

static int cmd_clear(int argc, char **argv) {
  (void)argc;
  (void)argv;
  printf("\x1b[2J\x1b[H");
  fflush(stdout);
  return 0;
}

static int cmd_reboot(int argc, char **argv) {
  (void)argc;
  (void)argv;
  printf("Rebooting...\r\n");
  fflush(stdout);
  delay(50);
  esp_restart();
  return 0;
}

static void register_commands() {
  ESP_ERROR_CHECK(esp_console_register_help_command());

  const esp_console_cmd_t sysinfo_cmd = {
      .command = "sysinfo",
      .help = "Show chip info, free heap, uptime, and VT100 probe status",
      .hint = NULL,
      .func = &cmd_sysinfo,
      .argtable = NULL,
  };
  ESP_ERROR_CHECK(esp_console_cmd_register(&sysinfo_cmd));

  const esp_console_cmd_t color_cmd = {
      .command = "color",
      .help = "Print ANSI 16-color palette test",
      .hint = NULL,
      .func = &cmd_color,
      .argtable = NULL,
  };
  ESP_ERROR_CHECK(esp_console_cmd_register(&color_cmd));

  s_led_args.state = arg_str1(NULL, NULL, "<on|off|toggle>", "Target LED state");
  s_led_args.end = arg_end(1);
  const esp_console_cmd_t led_cmd = {
      .command = "led",
      .help = "Control the onboard LED GPIO",
      .hint = NULL,
      .func = &cmd_led,
      .argtable = &s_led_args,
  };
  ESP_ERROR_CHECK(esp_console_cmd_register(&led_cmd));

  const esp_console_cmd_t wifi_cmd = {
      .command = "wifi_scan",
      .help = "Scan nearby 2.4 GHz Wi-Fi networks",
      .hint = NULL,
      .func = &cmd_wifi_scan,
      .argtable = NULL,
  };
  ESP_ERROR_CHECK(esp_console_cmd_register(&wifi_cmd));

  const esp_console_cmd_t clear_cmd = {
      .command = "clear",
      .help = "Clear the VT100 terminal screen",
      .hint = NULL,
      .func = &cmd_clear,
      .argtable = NULL,
  };
  ESP_ERROR_CHECK(esp_console_cmd_register(&clear_cmd));

  const esp_console_cmd_t reboot_cmd = {
      .command = "reboot",
      .help = "Restart the chip (re-runs ESC[6n] VT100 probe)",
      .hint = NULL,
      .func = &cmd_reboot,
      .argtable = NULL,
  };
  ESP_ERROR_CHECK(esp_console_cmd_register(&reboot_cmd));
}

void setup() {
  // Brief pause so USB-UART bridges settle before linenoise sends ESC[6n].
  delay(250);

  esp_console_repl_config_t repl_config = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
  repl_config.prompt = "\x1b[1;32mesp32s3>\x1b[0m ";
  repl_config.max_cmdline_length = 256;

  // Uncomment to run esp_console over native USB-Serial/JTAG (303a:1001) on
  // single-port ESP32-S3 / C3 / C6 / H2 boards instead of UART0 (CH34x/CP2102).
  // When using native USB-JTAG, compile with CDCOnBoot=default (no HWCDC).
  // #define USE_USB_SERIAL_JTAG_CONSOLE

  // Bind esp_console directly to UART0 (CH34x / CP2102 bridge port) by default.
  // Do NOT call Serial.begin() to avoid conflicting VFS UART drivers.
#if defined(USE_USB_SERIAL_JTAG_CONSOLE) && CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
  esp_console_dev_usb_serial_jtag_config_t usbjtag_config =
      ESP_CONSOLE_DEV_USB_SERIAL_JTAG_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(
      esp_console_new_repl_usb_serial_jtag(&usbjtag_config, &repl_config, &s_repl));
#else
  esp_console_dev_uart_config_t uart_config = ESP_CONSOLE_DEV_UART_CONFIG_DEFAULT();
  uart_config.baud_rate = 115200;
  ESP_ERROR_CHECK(esp_console_new_repl_uart(&uart_config, &repl_config, &s_repl));
#endif

  register_commands();

  printf("\r\n\x1b[1;36mSerialFlow ESP32-S3 esp_console ready\x1b[0m\r\n");
  printf("Type \x1b[1mhelp\x1b[0m, \x1b[1msysinfo\x1b[0m, \x1b[1mcolor\x1b[0m, or press \x1b[1mTab\x1b[0m to complete.\r\n");
  fflush(stdout);

  ESP_ERROR_CHECK(esp_console_start_repl(s_repl));
}

void loop() {
  // REPL runs inside its own FreeRTOS task created by esp_console_start_repl().
  vTaskDelay(pdMS_TO_TICKS(1000));
}
