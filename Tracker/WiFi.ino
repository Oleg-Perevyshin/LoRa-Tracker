// Работа WiFi и Web сервера

/************************************************************/
/* Построение окна настроек */
void build(sets::Builder& b) {
  b.Label(keys::DevName, "Device Name");
  
  /* Навигационные данные */
  if (b.beginGroup("")) {
    b.Label(-1, "", "NAVIGATION DATA", sets::Colors::Red);
    b.Label(keys::Data, "Time | Data", "00:00:00 | 00/00/0000", sets::Colors::Pink);
    b.Label(keys::Latitude, "Latitude, deg", "-", sets::Colors::Blue);
    b.Label(keys::Longitude, "Longitude, deg", "-", sets::Colors::Blue);
    b.Label(keys::Altitude, "Altitude, deg", "-", sets::Colors::Blue);
    b.Label(keys::Speed, "Speed, m/s", "-", sets::Colors::Red);
    b.Label(keys::Course, "Course, deg", "-", sets::Colors::Red);
    b.Label(keys::Satellites, "Satellites", "-", sets::Colors::Yellow);
    b.Label(keys::HDOP, "HDOP, m", "-", sets::Colors::Yellow);
    b.endGroup();
  }

  /* Настройки устройства */
  if (b.beginMenu("SETTINGS")) {
    /* Общие настройки */
    if (b.beginGroup("")) {
      b.Label(-1, "", "COMMON", sets::Colors::Red);
      b.Input(keys::DevName, "Device Name");
      b.Input(keys::DevApSSID, "AP SSID");
      b.Pass(keys::DevApPSK, "AP Password (min. 8)");
      b.endGroup();
    }
    /* Настройки радио канала */
    if (b.beginGroup("")) {
      b.Label(-1, "", "RADIO", sets::Colors::Red);
      b.Select(keys::DevTxPower, "Transmission Power", "Maximum;Enhanced;Medium;Minimum");
      b.Select(keys::DevAirDataRate, "Air Data Rate", "300 b/s;1200 b/s;2400 b/s;4800 b/s;9600 b/s;19200 b/s");
      b.Switch(keys::DevFixMode, "Fixed Mode");
      b.Slider(keys::DevSendTime, "Dispatch Period", 5, 100, 5, " sec");
      b.endGroup();
    }
    /* Настройки адреса трекера */
    if (b.beginGroup("")) {
      b.Label(-1, "", "TRACKER", sets::Colors::Red);
      b.Select(keys::DevID_Set, "Tracker ID for Set", "---;01;02;03;04;05;06;07;08;09;10");
      b.Slider(keys::DevLoRa_H, "Address High", 0, 255, 5, "");
      b.Slider(keys::DevLoRa_L, "Address Low", 0, 255, 5, "");
      b.Slider(keys::DevLoRa_Ch, "Radio Channel", 0, 31, 1, "");
      b.endGroup();
    }
    /* Настройки адреса базы (для режима Fixed) */
    if (b.beginGroup("")) {
      b.Label(-1, "", "BASE (For Fixed Mode)", sets::Colors::Red);
      b.Slider(keys::BaseLoRa_H, "Address High", 0, 255, 5, "");
      b.Slider(keys::BaseLoRa_L, "Address Low", 0, 255, 5, "");
      b.Slider(keys::BaseLoRa_Ch, "Radio Channel", 0, 31, 1, "");
      b.endGroup();
    }
    /* Настройки сервоприводов */
    if (b.beginGroup("")) {
      b.Label(-1, "", "Servo", sets::Colors::Red);
      b.Slider(keys::DevServo_1_min, "Servo 1 Min", 0, 180, 10, " deg");
      b.Slider(keys::DevServo_1_max, "Servo 1 Max", 0, 180, 10, " deg");
      b.endGroup();
    }

    /* Кнопки */
    if (b.beginButtons()) {
      if (b.Button(keys::btn_restart, "Restart", sets::Colors::Blue)) {
        restart();
      }
      if (b.Button(keys::btn_default_reset, "Default Settings", sets::Colors::Red)) {
        DEBUG_PRINT("WiFi", "Default Reset");
        db.clear();
        db.update();
        restart();
      }
      b.endButtons();
    }

    b.endMenu();
  }

  /* Сервис */
  if (b.beginMenu("SERVICE")) {
    /* Тест сервоприводов */
    if (b.beginGroup("")) {
      b.Label(-1, "", "Test Servo", sets::Colors::Red);
      b.Switch(keys::Valve, "Valve");
      b.Slider(keys::DevServo_1, "Servo 1", 0, 180, 10, " deg");
      b.endGroup();
    }

    b.endMenu();
  }

  /* Общая информация от устройстве */
  if (b.beginGroup("")) {
    b.Label(-1, "", "INFO", sets::Colors::Red);
    b.Label(keys::DevSN, "Serial Number");
    b.Label("FW Version", DEV_FW);
    b.endGroup();
  }
}

/************************************************************/
/* Обработка изменений настроек */
void onSettingsChange(sets::Widget& w) {
  if (w.id() == keys::DevName) {
    db[keys::DevName] = w.value().toString();
  } else if (w.id() == keys::DevApSSID) {
    db[keys::DevApSSID] = w.value().toString();
  } else if (w.id() == keys::DevApPSK) {
    if (isValidPassword(w.value()) == false) {
      DEBUG_PRINT("DevApPSK", "Short Password");
      db[keys::DevApPSK] = "";
    } else {
      db[keys::DevApPSK] = w.value().toString();
    }
  } else if (w.id() == keys::DevSendTime) {
    OS.setPeriod(4, w.value().toInt32() * 1000);
    db[keys::DevSendTime] = w.value().toInt32();
  } else if (w.id() == keys::DevID_Set) {
    db[keys::DevID_Set] = w.value().toInt32();
  } else if (w.id() == keys::Valve) {
    valve = w.value().toBool();
  } else if (w.id() == keys::DevServo_1) {
    servo_angle_1 = w.value().toInt32();
  }
  
  db.update();
  reConfig_LoRa();
}

/************************************************************/
/* Обновление данных в веб-интерфейсе */
void updateWebInterface() {
  TRACKER.update(keys::Data, (String)get_time_data());
  TRACKER.update(keys::Latitude, String((float)gnss.latitude / 1000000.0, 4));
  TRACKER.update(keys::Longitude, String((float)gnss.longitude / 1000000.0, 4));
  TRACKER.update(keys::Altitude, (float)gnss.altitude / 1000.0f);
  TRACKER.update(keys::Speed, (float)gnss.speed / 1000.0f);
  TRACKER.update(keys::Course, (float)gnss.course / 1000.0f);
  TRACKER.update(keys::Satellites, (uint8_t)gnss.satellites);
  TRACKER.update(keys::HDOP, (float)gnss.hdop / 10.0f);

  TRACKER.update(keys::DevTxPower, (uint8_t)db[keys::DevTxPower]);
  TRACKER.update(keys::DevAirDataRate, (uint8_t)db[keys::DevAirDataRate]);
  TRACKER.update(keys::DevFixMode, (bool)db[keys::DevFixMode]);

  TRACKER.update(keys::DevLoRa_H, (uint8_t)db[keys::DevLoRa_H]);
  TRACKER.update(keys::DevLoRa_L, (uint8_t)db[keys::DevLoRa_L]);
  TRACKER.update(keys::DevLoRa_Ch, (uint8_t)db[keys::DevLoRa_Ch]);
  TRACKER.update(keys::DevSendTime, (uint8_t)db[keys::DevSendTime]);

  TRACKER.update(keys::BaseLoRa_H, (uint8_t)db[keys::BaseLoRa_H]);
  TRACKER.update(keys::BaseLoRa_L, (uint8_t)db[keys::BaseLoRa_L]);
  TRACKER.update(keys::BaseLoRa_Ch, (uint8_t)db[keys::BaseLoRa_Ch]);

  TRACKER.update(keys::Valve, (bool)valve);
  TRACKER.update(keys::DevServo_1, (int16_t)servo_angle_1);
  TRACKER.update(keys::DevServo_1_min, (int16_t)db[keys::DevServo_1_min]);
  TRACKER.update(keys::DevServo_1_max, (int16_t)db[keys::DevServo_1_max]);

  TRACKER.update(keys::DevName, (String)db[keys::DevName]);
  TRACKER.update(keys::DevApSSID, (String)db[keys::DevApSSID]);
  TRACKER.update(keys::DevApPSK, (String)db[keys::DevApPSK]);
}

/************************************************************/
/* Инициализация WiFi */
void Init_WiFi(void) {
  if (!WiFi.mode(WIFI_AP)) {
    DEBUG_PRINT("ER!", "WiFi - mode(WIFI_AP)");
    return;
  }

  /* Настройка режима AP */
  IPAddress address(192, 168, 108, 1);
  IPAddress netmask(255, 255, 255, 0);
  IPAddress gateway(192, 168, 108, 1);
  if (!WiFi.softAPConfig(address, gateway, netmask)) {
    DEBUG_PRINT("ER!", "WiFi - softAPConfig");
    return;
  }

  if (!WiFi.softAP(db[keys::DevApSSID], db[keys::DevApPSK])) {
    DEBUG_PRINT("ER!", "WiFi - softAP");
    return;
  }

  WiFi.setTxPower(WIFI_POWER_2dBm);
  DEBUG_PRINT("OK!", "Init WiFi | AP SSID: %s, IP: %s", db[keys::DevApSSID].toString().c_str(), WiFi.softAPIP().toString().c_str());

  TRACKER.begin();
  TRACKER.onBuild(build);
  // TRACKER.onUpdate(update);
}




/************************************************************/
/* Построение окна настроек */
// void build(sets::Builder& b) {
//   /* Отслеживание действий по виджетам  */
//   if (b.build().isAction()) {
//     if (b.build().id() == keys::DevName) {
//       db[keys::DevName] = b.build().value().toString();
//       db.update();
//     } else if (b.build().id() == keys::DevApSSID) {
//       db[keys::DevApSSID] = b.build().value().toString();
//       db.update();
//     } else if (b.build().id() == keys::DevApPSK) {
//       if (isValidPassword(b.build().value()) == false) {
//         DEBUG_PRINT("DevApPSK", "Short Password");
//         db[keys::DevApPSK] = "";
//       }
//       db[keys::DevApPSK] = b.build().value().toString();
//       db.update();
//     } else if (b.build().id() == keys::DevSendTime) {
//       OS.setPeriod(4, b.build().value().toInt32() * 1000);
//       db[keys::DevSendTime] = b.build().value().toInt32();
//       db.update();
//     } else if (b.build().id() == keys::DevID_Set) {
//       db[keys::DevID_Set] = b.build().value().toInt32();
//       db.update();
//     } else if (b.build().id() == keys::Valve) {
//       valve = b.build().value().toBool();
//     } else if (b.build().id() == keys::DevServo_1) {
//       servo_angle_1 = b.build().value();
//     } else {
//       db.update();
//       reConfig_LoRa();
//     }
//   }

//   b.Label(keys::DevName, "Device Name");
//   /* Навигационные данные */
//   if (b.beginGroup("")) {
//     b.Label(-1, "", "NAVIGATION DATA", sets::Colors::Red);
//     b.Label(keys::Data, "Time | Data", "00:00:00 | 00/00/0000", sets::Colors::Pink);
//     b.Label(keys::Latitude, "Latitude, deg", "-", sets::Colors::Blue);
//     b.Label(keys::Longitude, "Longitude, deg", "-", sets::Colors::Blue);
//     b.Label(keys::Altitude, "Altitude, deg", "-", sets::Colors::Blue);
//     b.Label(keys::Speed, "Speed, m/s", "-", sets::Colors::Red);
//     b.Label(keys::Course, "Course, deg", "-", sets::Colors::Red);
//     b.Label(keys::Satellites, "Satellites", "-", sets::Colors::Yellow);
//     b.Label(keys::HDOP, "HDOP, m", "-", sets::Colors::Yellow);
//     b.endGroup();
//   }

//   /* Настройки устройства */
//   if (b.beginMenu("SETTINGS")) {
//     /* Общие настройки */
//     if (b.beginGroup("")) {
//       b.Label(-1, "", "COMMON", sets::Colors::Red);
//       b.Input(keys::DevName, "Device Name");
//       b.Input(keys::DevApSSID, "AP SSID");
//       b.Pass(keys::DevApPSK, "AP Password (min. 8)");
//       b.endGroup();
//     }
//     /* Настройки радио канала */
//     if (b.beginGroup("")) {
//       b.Label(-1, "", "RADIO", sets::Colors::Red);
//       b.Select(keys::DevTxPower, "Transmission Power", "Maximum;Enhanced;Medium;Minimum");
//       b.Select(keys::DevAirDataRate, "Air Data Rate", "300 b/s;1200 b/s;2400 b/s;4800 b/s;9600 b/s;19200 b/s");
//       b.Switch(keys::DevFixMode, "Fixed Mode");
//       b.Slider(keys::DevSendTime, "Dispatch Period", 5, 100, 5, " sec");
//       b.endGroup();
//     }
//     /* Настройки адреса трекера */
//     if (b.beginGroup("")) {
//       b.Label(-1, "", "TRACKER", sets::Colors::Red);
//       b.Select(keys::DevID_Set, "Tracker ID for Set", "---;01;02;03;04;05;06;07;08;09;10");
//       b.Slider(keys::DevLoRa_H, "Address High", 0, 255, 5, "");
//       b.Slider(keys::DevLoRa_L, "Address Low", 0, 255, 5, "");
//       b.Slider(keys::DevLoRa_Ch, "Radio Channel", 0, 31, 1, "");
//       b.endGroup();
//     }
//     /* Настройки адреса базы (для режима Fixed) */
//     if (b.beginGroup("")) {
//       b.Label(-1, "", "BASE (For Fixed Mode)", sets::Colors::Red);
//       b.Slider(keys::BaseLoRa_H, "Address High", 0, 255, 5, "");
//       b.Slider(keys::BaseLoRa_L, "Address Low", 0, 255, 5, "");
//       b.Slider(keys::BaseLoRa_Ch, "Radio Channel", 0, 31, 1, "");
//       b.endGroup();
//     }
//     /* Настройки сервоприводов */
//     if (b.beginGroup("")) {
//       b.Label(-1, "", "Servo", sets::Colors::Red);
//       b.Slider(keys::DevServo_1_min, "Servo 1 Min", 0, 180, 10, " deg");
//       b.Slider(keys::DevServo_1_max, "Servo 1 Max", 0, 180, 10, " deg");
//       b.endGroup();
//     }

//     /* Кнопки */
//     if (b.beginButtons()) {
//       if (b.Button(keys::btn_restart, "Restart", sets::Colors::Blue)) {
//         restart();
//       }
//       if (b.Button(keys::btn_default_reset, "Default Settings", sets::Colors::Red)) {
//         DEBUG_PRINT("WiFi", "Default Reset");
//         db.clear();
//         db.update();
//         restart();
//       }
//       b.endButtons();
//     }

//     b.endMenu();
//   }

//   /* Сервис */
//   if (b.beginMenu("SERVICE")) {
//     /* Тест сервоприводов */
//     if (b.beginGroup("")) {
//       b.Label(-1, "", "Test Servo", sets::Colors::Red);
//       b.Switch(keys::Valve, "Valve");
//       b.Slider(keys::DevServo_1, "Servo 1", 0, 180, 10, " deg");
//       b.endGroup();
//     }

//     b.endMenu();
//   }

//   /* Общая информация от устройстве */
//   if (b.beginGroup("")) {
//     b.Label(-1, "", "INFO", sets::Colors::Red);
//     b.Label(keys::DevSN, "Serial Number");
//     b.Label("FW Version", DEV_FW);
//     b.endGroup();
//   }
// }


// /************************************************************/
// /* Обновление Web интерфейка */
// void update(sets::Updater& upd) {
//   /* Можно отправить значение по имени (хэшу) виджета */
//   upd.update(keys::Data, (String)get_time_data());
//   upd.update(keys::Latitude, String((float)gnss.latitude / 1000000.0, 4));
//   upd.update(keys::Longitude, String((float)gnss.longitude / 1000000.0, 4));
//   upd.update(keys::Altitude, (float)gnss.altitude / 1000.0f);
//   upd.update(keys::Speed, (float)gnss.speed / 1000.0f);
//   upd.update(keys::Course, (float)gnss.course / 1000.0f);
//   upd.update(keys::Satellites, (uint8_t)gnss.satellites);
//   upd.update(keys::HDOP, (float)gnss.hdop / 10.0f);

//   upd.update(keys::DevTxPower, (uint8_t)db[keys::DevTxPower]);
//   upd.update(keys::DevAirDataRate, (uint8_t)db[keys::DevAirDataRate]);
//   upd.update(keys::DevFixMode, (bool)db[keys::DevFixMode]);

//   upd.update(keys::DevLoRa_H, (uint8_t)db[keys::DevLoRa_H]);
//   upd.update(keys::DevLoRa_L, (uint8_t)db[keys::DevLoRa_L]);
//   upd.update(keys::DevLoRa_Ch, (uint8_t)db[keys::DevLoRa_Ch]);
//   upd.update(keys::DevSendTime, (uint8_t)db[keys::DevSendTime]);

//   upd.update(keys::BaseLoRa_H, (uint8_t)db[keys::BaseLoRa_H]);
//   upd.update(keys::BaseLoRa_L, (uint8_t)db[keys::BaseLoRa_L]);
//   upd.update(keys::BaseLoRa_Ch, (uint8_t)db[keys::BaseLoRa_Ch]);

//   upd.update(keys::Valve, (bool)valve);
//   upd.update(keys::DevServo_1, (int16_t)servo_angle_1);
//   upd.update(keys::DevServo_1_min, (int16_t)db[keys::DevServo_1_min]);
//   upd.update(keys::DevServo_1_max, (int16_t)db[keys::DevServo_1_max]);

//   upd.update(keys::DevName, (String)db[keys::DevName]);
//   upd.update(keys::DevApSSID, (String)db[keys::DevApSSID]);
//   upd.update(keys::DevApPSK, (String)db[keys::DevApPSK]);
// }