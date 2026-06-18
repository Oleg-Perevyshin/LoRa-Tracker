/*
  Работа с основным отладочным UART (на USB)
*/


/************************************************************/
/* Инициализация UART */
void Init_Debug_Port(void) {
  USBSerialDebug.begin(115200);
  DEBUG_PRINT("OK!", "Init Debug Module");
  delay(100);
}

/************************************************************/
/* Формирователи пакетов для отправки в UART */
void DEBUG_PRINT(const String &argument, const char *format, ...) {
  if (USBSerialDebug) {
    if (argument.isEmpty()) {
      USBSerialDebug.println("Error | DEBUG_PRINT | Argument is Empty");
      return;
    }

    va_list args;
    va_start(args, format);
    char value[1024];
    int len = vsnprintf(value, sizeof(value), format, args);
    va_end(args);
    if (len < 0 || len >= sizeof(value)) {
      USBSerialDebug.println("Error | DEBUG_PRINT | Data too Long");
      return;
    }

    USBSerialDebug.println(argument + ": " + value);
  }
}


/************************************************************/
/* Задача для работы с UART */
void Task_Debug_Port(void) {
  if (USBSerialDebug) {
    while (USBSerialDebug.available() > 0) {
      String inputStr = USBSerialDebug.readStringUntil('\n');

      /* Проверяем, что входная строка не менее 5 символов (Header:x) */
      if (inputStr.length() < 5) { DEBUG_PRINT("ER!", "Empty Input Data"); }

      String header, argument, value;
      int colonPos = inputStr.indexOf(':');
      if (colonPos != -1) {
        header = inputStr.substring(0, colonPos);
        int equalPos = inputStr.indexOf('=', colonPos);
        if (equalPos != -1) {
          argument = inputStr.substring(colonPos + 1, equalPos);
          value = inputStr.substring(equalPos + 1);
        } else {
          argument = inputStr.substring(colonPos + 1);
          value = "";
        }
      } else {
        header = inputStr;
        argument = "";
        value = "";
      }

      /* Проверяем, что заголовок не пуст */
      if (header.length() < 3) { DEBUG_PRINT("ER!", "Empty Header"); }

      if (header == "GET") {
        parser_get(argument, value);
      } else if (header == "SET") {
        parser_set(argument, value);
      } else {
        DEBUG_PRINT("ER!", "Unknown header");
      }
    }
  }
}


/************************************************************/
/* Обработчик заголовков GET */
void parser_get(String argument, String value) {
  if (argument == "Config") {
    db.dump(USBSerialDebug);
  } else if (argument == "NavData") {
    char buf_gnss_data[256];
    snprintf(buf_gnss_data, sizeof(buf_gnss_data),
             "%s || Base: %s | LAT: %ld, LNG: %ld, ALT: %ld | SPD: %ld, CRS: %ld | SAT: %d, HDOP: %d",
             get_time_data(gnss.hour, gnss.minute, gnss.second, gnss.day, gnss.month, gnss.year),
             get_id_data(0, db["BaseID_H"].toInt(), db["BaseID_L"].toInt(), db["BaseChannel"].toInt()),
             gnss.latitude, gnss.longitude, gnss.altitude,
             gnss.speed, gnss.course, gnss.satellites, gnss.hdop);
    DEBUG_PRINT("GNSS Data", "%s", buf_gnss_data);
  } else DEBUG_PRINT("GET", "Unknown Argument");
}


/* Обработчик заголовков SET */
void parser_set(String argument, String value) {
  if (argument == "Restart") {
    DEBUG_PRINT("SYS", "Restart Device...");
    restart();
  } else if (argument == "DefConfig") {
    DEBUG_PRINT("SYS", "Default Reset");
    db.clear();
    db.update();
    Init_Config();
    restart();
  } else DEBUG_PRINT("SET", "Unknown Argument");
}
