/*
  Работа с основным отладочным UART (на USB)
*/


HWCDC USBSerialDebug;  // Отладочный последовательный порт через USB */


/************************************************************/
/* Инициализация UART */
void Init_Debug_Port(void) {
  USBSerialDebug.begin(115200);
  DEBUG_PRINT("OK!", "Init Debug");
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
    char buf_gnss_data[128];
    snprintf(buf_gnss_data, sizeof(buf_gnss_data),
             "Lat: %ld, Lng: %ld, Alt: %ld | Spd: %ld, Crs: %ld | Sat: %d, HDOP: %d",
             gnss.latitude, gnss.longitude, gnss.altitude,
             gnss.speed, gnss.course, gnss.satellites, gnss.hdop);
    DEBUG_PRINT("GNSS Data", "%s", buf_gnss_data);
  }
  /* Получить состояние клапана и угол Сервопривода */
  else if (argument == "IO-State") {
    DEBUG_PRINT("Valve", "%d", valve);
    DEBUG_PRINT("Servo Angle 1", "%d", servo_angle_1);
  } else DEBUG_PRINT("GET", "Unknown Argument");
}


/************************************************************/
/* Обработчик заголовков SET */
void parser_set(String argument, String value) {
  /* Перезагрузка */
  if (argument == "Restart") {
    DEBUG_PRINT("SYS", "Restart Device...");
    restart();
  }
  /* Сброс настроек */
  else if (argument == "DefConfig") {
    DEBUG_PRINT("SYS", "Default Reset");
    db.clear();
    db.update();
    restart();
  }
  /* Имя устройства */
  else if (argument == "DevName") {
    if (isValidString(value)) {
      db[keys::DevName] = value;
      db.update();
      DEBUG_PRINT("DevName", "%s", db[keys::DevName]);
    } else DEBUG_PRINT("ER!", "Invalid DevName Value");
  }
  /* Настройки LoRa */
  else if (argument == "DevLoRa_H") {
    if (isValidNumber(value)) {
      db[keys::DevLoRa_H] = value.toInt();
      db.update();
      DEBUG_PRINT("DevLoRa_H", "%d", db[keys::DevLoRa_H]);
    } else DEBUG_PRINT("ER!", "Invalid DevLoRa_H Value");
  } else if (argument == "DevLoRa_L") {
    if (isValidNumber(value)) {
      db[keys::DevLoRa_L] = value.toInt();
      db.update();
      DEBUG_PRINT("DevLoRa_L", "%d", db[keys::DevLoRa_L]);
    } else DEBUG_PRINT("ER!", "Invalid DevLoRa_L Value");
  } else if (argument == "DevLoRa_Ch") {
    if (isValidNumber(value)) {
      db[keys::DevLoRa_Ch] = value.toInt();
      db.update();
      DEBUG_PRINT("DevLoRa_Ch", "%d", db[keys::DevLoRa_Ch]);
    } else DEBUG_PRINT("ER!", "Invalid DevLoRa_Ch Value");
  } else if (argument == "DevSendTime") {
    if (isValidNumber(value)) {
      db[keys::DevSendTime] = value.toInt();
      OS.setPeriod(4, value.toInt() * 1000);
      db.update();
      DEBUG_PRINT("DevSendTime", "%d", db[keys::DevSendTime]);
    } else DEBUG_PRINT("ER!", "Invalid DevSendTime Value");
  }
  /* Настройки БАЗЫ LoRa */
  else if (argument == "BaseLoRa_H") {
    if (isValidNumber(value)) {
      db[keys::BaseLoRa_H] = value.toInt();
      db.update();
      DEBUG_PRINT("BaseLoRa_H", "%d", db[keys::BaseLoRa_H]);
    } else DEBUG_PRINT("ER!", "Invalid BaseLoRa_H Value");
  } else if (argument == "BaseLoRa_L") {
    if (isValidNumber(value)) {
      db[keys::BaseLoRa_L] = value.toInt();
      db.update();
      DEBUG_PRINT("BaseLoRa_L", "%d", db[keys::BaseLoRa_L]);
    } else DEBUG_PRINT("ER!", "Invalid BaseLoRa_L Value");
  } else if (argument == "BaseLoRa_Ch") {
    if (isValidNumber(value)) {
      db[keys::BaseLoRa_Ch] = value.toInt();
      db.update();
      DEBUG_PRINT("BaseLoRa_Ch", "%d", db[keys::BaseLoRa_Ch]);
    } else DEBUG_PRINT("ER!", "Invalid BaseLoRa_Ch Value");
  }
  /* Настройки WiFi */
  else if (argument == "ApSSID") {
    if (isValidString(value)) {
      db[keys::DevApSSID] = value;
      db.update();
      DEBUG_PRINT("DevApSSID", "%s", db[keys::DevApSSID]);
    } else DEBUG_PRINT("ER!", "Invalid ApSSID Value");
  } else if (argument == "ApPSK") {
    if (isValidPassword(value)) {
      db[keys::DevApPSK] = value;
      db.update();
      DEBUG_PRINT("DevApPSK", "%s", db[keys::DevApPSK]);
    } else {
      db[keys::DevApPSK] = "";
      db.update();
      DEBUG_PRINT("DevApPSK", "%s", db[keys::DevApPSK]);
    }
  }
  /* Установка состояния клапана */
  else if (argument == "Valve") {
    if (isValidNumber(value)) {
      valve = value.toInt();
      DEBUG_PRINT("Valve", "%d", valve);
    } else DEBUG_PRINT("ER!", "Invalid SRV 1 Value");
  }
  /* Установка углов Сервоприводов */
  else if (argument == "SrvAN_1") {
    if (isValidNumber(value)) {
      servo_angle_1 = value.toInt();
      DEBUG_PRINT("SrvAN_1", "%d", servo_angle_1);
    } else DEBUG_PRINT("ER!", "Invalid SRV 1 Value");
  } else DEBUG_PRINT("SET", "Unknown Argument");
}
