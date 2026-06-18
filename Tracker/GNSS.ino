/*
  Работа с GNSS
*/

/* Настройки GNSS UART */
#define GNSS_SPEED 9600 /* Скорость порта */
#define GNSS_PIN_TX 43  /* Подключаем к GNSS Rx (стандартные IO UART0) */
#define GNSS_PIN_RX 44  /* Подключаем к GNSS Tx (стандартные IO UART0) */


/************************************************************/
/* Инициализация UART для GNSS */
HardwareSerial GNSS_Serial(0);
char nmeaBuffer[128];
MicroNMEA nmea_data(nmeaBuffer, sizeof(nmeaBuffer));


/************************************************************/
/* Инициализация GNSS */
void Init_GNSS(void) {
  do {
    GNSS_Serial.begin(GNSS_SPEED, SERIAL_8N1, GNSS_PIN_RX, GNSS_PIN_TX);
  } while (!GNSS_Serial);
  // MicroNMEA::sendSentence(GNSS_Serial, "$PNVGNME,2,9,1");  // Пример отправки команды в GNSS модуль для настройки
  DEBUG_PRINT("OK!", "Init GNSS");
  delay(100);
}


/************************************************************/
/* Задача работы с GNSS модулем */
void Task_GNSS(void) {
  while (GNSS_Serial.available()) {
    char c = GNSS_Serial.read();
    if (nmea_data.process(c)) return;
  }

  if (nmea_data.isValid()) {
    gnss.hour = nmea_data.getHour();
    gnss.minute = nmea_data.getMinute();
    gnss.second = nmea_data.getSecond();
    gnss.day = nmea_data.getDay();
    gnss.month = nmea_data.getMonth();
    gnss.year = nmea_data.getYear();

    gnss.latitude = (int32_t)nmea_data.getLatitude();
    gnss.longitude = (int32_t)nmea_data.getLongitude();
    nmea_data.getAltitude(gnss.altitude);
    gnss.speed = (int32_t)nmea_data.getSpeed();
    gnss.course = (int32_t)nmea_data.getCourse();
    gnss.satellites = nmea_data.getNumSatellites();
    gnss.hdop = nmea_data.getHDOP();
    status_led_red = 0;
    status_led_green = 1;
    status_led_blue = 0;
  }
}
