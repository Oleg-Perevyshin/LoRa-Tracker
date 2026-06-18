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
#include <ESP32Servo.h>

#include "EBYTE.hpp"

/************************************************************/
/* НАСТРОЙКИ ПО УМОЛЧАНИЮ */
#define DEV_FW "3.95"            /* Версия прошивки */
#define DEV_POWER OPT_TP24       /* Мощность передачи 24 dBm */
#define DEV_ADR ADR_2400         /* Скорость передачи по радио каналу 2.4 kb/s */
#define DEV_TX_MODE OPT_FMENABLE /* Режим передачи Fix Mode */
#define DEV_ID_SET 1             /* ID Устройства в рамках комплекта */
#define DEV_LORA_H 5             /* Старший байт адреса Устройства */
#define DEV_LORA_L 10            /* Младший байт адреса Устройства */
#define DEV_LORA_CH 15           /* Частотный канал Устройства */
#define DEV_SEND_TIME 30         /* Период отправки данные LoRa, 30 сек */
#define VALVE_1 false            /* Клапан */
#define DEV_SRV_1_MIN 20         /* Минимальный угол Сервопривода 1 */
#define DEV_SRV_1_MAX 70         /* Максимальный угол Сервопривода 1 */
#define BASE_LORA_H 25           /* Старший байт адреса БАЗЫ */
#define BASE_LORA_L 50           /* Младший байт адреса БАЗЫ */
#define BASE_LORA_CH 8           /* Частотный канал БАЗЫ */


/************************************************************/
GyverOS<6> OS;                              /* Максимальное количество задач */
GyverDBFile db(&LittleFS, "/config.db");    /* Автоматическая база данных для хранения настроек */
SettingsGyver TRACKER("GNSS Tracker", &db); /* Указываем заголовок меню и подключаемся к базе данных */


/************************************************************/
/* Навигационные данные от локального GNSS */
struct GNSS {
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
  uint8_t hdop = 0;       /* Точность позиционирования (11 соответствует 1.1) */
} gnss;


/************************************************************/
/* Ключи для хранения в базе данных */
DB_KEYS(keys,
        Data,
        Latitude,
        Longitude,
        Altitude,
        Speed,
        Course,
        Satellites,
        HDOP,

        DevTxPower,
        DevAirDataRate,
        DevFixMode,
        DevID_Set,
        DevLoRa_H,
        DevLoRa_L,
        DevLoRa_Ch,
        DevSendTime,
        BaseLoRa_H,
        BaseLoRa_L,
        BaseLoRa_Ch,

        Valve,
        DevServo_1,
        DevServo_1_min,
        DevServo_1_max,

        DevName,
        DevSN,

        DevApSSID,
        DevApPSK,

        btn_restart,
        btn_default_reset);


/************************************************************/
bool valve = false;                    /* Начальное состояние клапана */
int16_t servo_angle_1 = DEV_SRV_1_MIN; /* Текущий угол серво машинки 1 */


/************************************************************/
/* Светодиод статуса */
#define RGB_LED_PIN 21
#define RGB_BRIGHTNESS_MAX 90
#define RGB_BRIGHTNESS_MIN 10
uint8_t status_led_red = 1, status_led_green = 1, status_led_blue = 1;
// void Task_Blink() {
//   static uint8_t rgb_brightness = RGB_BRIGHTNESS_MIN;
//   static bool dir = false;
//   if (dir) {
//     rgb_brightness++;
//     rgb_brightness >= RGB_BRIGHTNESS_MAX ? dir = false : dir = true;
//   } else {
//     rgb_brightness--;
//     rgb_brightness <= RGB_BRIGHTNESS_MIN ? dir = true : dir = false;
//   }
//   /* Изменение яркости цвета */
//   neopixelWrite(RGB_LED_PIN, status_led_red * rgb_brightness, status_led_green * rgb_brightness, status_led_blue * rgb_brightness);
//   // rgbLedWrite(RGB_LED_PIN, status_led_red * rgb_brightness, status_led_green * rgb_brightness, status_led_blue * rgb_brightness);
// }


/************************************************************/
/* Инициализация и настройка устройства */
void setup() {
  /* Начальная задержка */
  delay(500);

  /* Инициализация порта для отладки */
  Init_Debug_Port();

  /* Инициализация параметров */
  Init_Config();

  /* Инициализация серво приводов */
  Init_IO();

  /* Инициализация навигации */
  Init_GNSS();

  /* Инициализация WiFi */
  Init_WiFi();

  /* Инициализация LoRa */
  Init_LoRa();

  /* Подключаем задачи (порядковый номер, имя функции, период в мс) */
  OS.attach(0, Task_Debug_Port, 10);
  OS.attach(1, Task_GNSS, 25);
  OS.attach(2, Task_IO_Control, 100);
  OS.attach(3, Task_LoRaReceiver, 10);
  OS.attach(4, Task_LoRaTransmitter, db[keys::DevSendTime].toInt32() * 1000);
  // OS.attach(5, Task_Blink, 10);
}


/************************************************************/
/* Основной цикл программы */
void loop() {
  OS.tick();
  TRACKER.tick();

  // Проверка изменений настроек
  if (TRACKER.changed()) {
    onSettingsChange(TRACKER.lastWidget());
  }

  // Периодическое обновление интерфейса (каждые 2 секунды)
  static uint32_t last_update = 0;
  if (millis() - last_update > 2000) {
    updateWebInterface();
    last_update = millis();
  }
}
