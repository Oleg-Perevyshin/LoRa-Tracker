/*
  GNSS + LoRa
  ESP32 S3 Zero

  https://github.com/earlephilhower/arduino-littlefs-upload
  https://github.com/dankeboy36/esp-exception-decoder
*/

#include <Arduino.h>
#include <USB.h>
#include <HardwareSerial.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <GyverOS.h>
#include <SettingsGyver.h>
#include <GyverDBFile.h>
#include <MicroNMEA.h>

#include "EBYTE.hpp"


/************************************************************/
/* НАСТРОЙКИ ПО УМОЛЧАНИЯ */
#define BASE_FW "1.28"            /* Версия прошивки */
#define BASE_POWER OPT_TP24       /* Мощность передачи 24 dBm */
#define BASE_ADR ADR_2400         /* Скорость передачи по радио каналу 2.4 kb/s */
#define BASE_TX_MODE OPT_FMENABLE /* Режим передачи Fix Mode */
#define BASE_ADDR_H 25            /* Старший байт адреса Устройства */
#define BASE_ADDR_L 50            /* Младший байт адреса Устройства */
#define BASE_CHANNEL 8            /* Частотный канал Устройства */
#define BASE_AP_MODE 0            /* Режим работы WiFi - AP (основной) */
#define BASE_APSTA_MODE 1         /* Режим работы WiFi - AP+STA */


/* -------------------------------------------------------------------------- */
HWCDC USBSerialDebug;                    /* Отладочный последовательный порт через USB */
GyverOS<4> OS;                           /* Максимальное количество задач */
GyverDBFile db(&LittleFS, "/config.db"); /* Автоматическая база данных для хранения настроек */
SettingsGyver BASE("GNSS Base", &db);    /* Указываем заголовок меню и подключаемся к базе данных */


/************************************************************/
/* Светодиод статуса */
#define RGB_LED_PIN 21
#define RGB_BRIGHTNESS_MAX 90
#define RGB_BRIGHTNESS_MIN 10
uint8_t status_led_red = 1, status_led_green = 1, status_led_blue = 1;
void Task_Blink() {
  static uint8_t rgb_brightness = RGB_BRIGHTNESS_MIN;
  static bool dir = false;
  if (dir) {
    rgb_brightness++;
    rgb_brightness >= RGB_BRIGHTNESS_MAX ? dir = false : dir = true;
  } else {
    rgb_brightness--;
    rgb_brightness <= RGB_BRIGHTNESS_MIN ? dir = true : dir = false;
  }
  /* Изменение яркости цвета */
  neopixelWrite(RGB_LED_PIN, status_led_red * rgb_brightness, status_led_green * rgb_brightness, status_led_blue * rgb_brightness);
  // rgbLedWrite(RGB_LED_PIN, status_led_red * rgb_brightness, status_led_green * rgb_brightness, status_led_blue * rgb_brightness);
}


/* -------------------------------------------------------------------------- */
/* Навигационные данные от локального GNSS */ struct GNSS {
  uint8_t hour = 0;       /* Часы */
  uint8_t minute = 0;     /* Минуты */
  uint8_t second = 0;     /* Секунды */
  uint8_t day = 0;        /* День */
  uint8_t month = 0;      /* Месяц */
  uint16_t year = 0;      /* Год */
  int32_t latitude = 0;   /* Широта (миллионные доли градуса) */
  int32_t longitude = 0;  /* Долгота (миллионные доли градуса) */
  int32_t altitude = 0;   /* Высота (миллиметр) */
  int32_t speed = 0;      /* Скорость */
  int32_t course = 0;     /* Курс (тысячные доли градуса по часовой стрелке от севера) */
  uint8_t satellites = 0; /* Количество видимых спутников (штук) */
  uint8_t hdop = 0;       /* Точность позиционирования (десяе доли, 11 соответствует 1.1) */
} gnss;


/* Структура данных от удаленного трекера #1 */
#pragma pack(push, 1)
struct GNSS_TRACKER_DATA {
  uint8_t dev_id_set;      /* ID Устройства в рамках комплекта */
  uint8_t dev_id_h = 0;    /* ID Устройства старший байт (соответствует байту адреса) */
  uint8_t dev_id_l = 0;    /* ID Устройства младший байт (соответствует байту адреса) */
  uint8_t dev_channel = 0; /* Частотный канал Устройства */
  int32_t latitude = 0;    /* Широта (миллионные доли градуса) */
  int32_t longitude = 0;   /* Долгота (миллионные доли градуса) */
  int32_t altitude = 0;    /* Высота (миллиметр) */
  int32_t speed = 0;       /* Скорость */
  int32_t course = 0;      /* Курс (тысячные доли градуса по часовой стрелке от севера) */
  uint8_t satellites = 0;  /* Количество видимых спутников (штук) */
  uint8_t hdop = 0;        /* Точность позиционирования (десятые доли, 11 соответствует 1.1) */
  bool valve = 0;          /* Текущее состояние клапана */
  int16_t servo_angle = 0; /* Текущий угол серво машинки */
  float distance = 0.0;    /* Расстояние между базой и трекером */
};
GNSS_TRACKER_DATA tracker_temp;
GNSS_TRACKER_DATA tracker_1;
GNSS_TRACKER_DATA tracker_2;
GNSS_TRACKER_DATA tracker_3;
#pragma pack(pop)


/* Ключи для хранения в базе данных */
DB_KEYS(keys,
        LocalData,
        LocalLatitude,
        LocalLongitude,
        LocalAltitude,
        LocalSpeed,
        LocalCourse,
        LocalNumSatellites,
        LocalHDOP,

        RemDevID_1,
        RemLatitude_1,
        RemLongitude_1,
        RemAltitude_1,
        RemDistance_1,
        RemSpeed_1,
        RemCourse_1,
        RemNumSatellites_1,
        RemHDOP_1,
        RemDevValve_1,
        RemDevServo_1,
        btn_servo_min_1,
        btn_servo_max_1,
        btn_remote_restart_1,

        RemDevID_2,
        RemLatitude_2,
        RemLongitude_2,
        RemAltitude_2,
        RemDistance_2,
        RemSpeed_2,
        RemCourse_2,
        RemNumSatellites_2,
        RemHDOP_2,
        RemDevValve_2,
        RemDevServo_2,
        btn_servo_min_2,
        btn_servo_max_2,
        btn_remote_restart_2,

        RemDevID_3,
        RemLatitude_3,
        RemLongitude_3,
        RemAltitude_3,
        RemDistance_3,
        RemSpeed_3,
        RemCourse_3,
        RemNumSatellites_3,
        RemHDOP_3,
        RemDevValve_3,
        RemDevServo_3,
        btn_servo_min_3,
        btn_servo_max_3,
        btn_remote_restart_3,

        BaseTxPower,
        BaseAirDataRate,
        BaseFixMode,
        BaseID_H,
        BaseID_L,
        BaseChannel,

        BaseName,
        BaseSN,

        BaseWiFiMode,
        BaseStaSSID,
        BaseStaPSK,
        BaseApSSID,
        BaseApPSK,

        btn_restart,
        btn_default_reset);
/* -------------------------------------------------------------------------- */


void setup() {
  /* Начальная задержка */
  delay(500);

  /* Инициализация порта для отладки */
  Init_Debug_Port();

  /* Инициализация параметров */
  Init_Config();

  /* Инициализация светодиода Статус */
  pinMode(RGB_LED_PIN, OUTPUT);
  neopixelWrite(RGB_LED_PIN, RGB_BRIGHTNESS_MIN, RGB_BRIGHTNESS_MIN, RGB_BRIGHTNESS_MIN);

  /* Инициализация навигации */
  Init_GNSS();

  /* Инициализация WiFi */
  Init_WiFi();

  /* Инициализация модуля LoRa */
  Init_LoRa();

  /* Подключаем задачи (порядковый номер, имя функции, период в мс) */
  OS.attach(0, Task_Debug_Port, 10);
  OS.attach(1, Task_GNSS, 25);
  OS.attach(2, Task_LoRaReceiver, 10);
  OS.attach(3, Task_Blink, 10);
}


void loop() {
  OS.tick();
  BASE.tick();
}
