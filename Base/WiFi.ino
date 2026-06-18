// Работа WiFi и Web сервера


enum CMD_TYPE {
  RESTART = 0,     /* Перезагрузка */
  VALVE_STATE = 1, /* Сотояние клапана */
  SRV_ANGLE = 2,   /* Установка угла для обоих серво приводов */
};


/* Построение окна настроек */
void build(sets::Builder& b) {
  /* Отслеживание действий по виджетам  */
  if (b.build.isAction()) {
    if (b.build.id == keys::BaseName) {
      db.update();
    } else if (b.build.id == keys::BaseWiFiMode) {
      db.update();
    } else if (b.build.id == keys::BaseStaSSID) {
      db.update();
    } else if (b.build.id == keys::BaseStaPSK) {
      db.update();
    } else if (b.build.id == keys::BaseApSSID) {
      db.update();
    } else if (b.build.id == keys::BaseApPSK) {
      if (isValidPassword(b.build.value) == false) {
        DEBUG_PRINT("BaseApPSK", "Short Password");
        db["ApPSK"] = "";
      }
      db.update();
    }

    else if (b.build.id == keys::RemDevValve_1) {
      /* Включение/Выключение клапана */
      send_lora(tracker_1.dev_id_set, tracker_1.dev_id_h, tracker_1.dev_id_l, tracker_1.dev_channel, VALVE_STATE, b.build.value, true);
    } else if (b.build.id == keys::btn_servo_min_1) {
      /* Установить минимальный угол сервопривода */
      send_lora(tracker_1.dev_id_set, tracker_1.dev_id_h, tracker_1.dev_id_l, tracker_1.dev_channel, SRV_ANGLE, -361, true);
    } else if (b.build.id == keys::btn_servo_max_1) {
      /* Установить максимальный угол сервопривода */
      send_lora(tracker_1.dev_id_set, tracker_1.dev_id_h, tracker_1.dev_id_l, tracker_1.dev_channel, SRV_ANGLE, 361, true);
    } else if (b.build.id == keys::btn_remote_restart_1) {
      /* Перезагрузить удаленный трекер */
      send_lora(tracker_1.dev_id_set, tracker_1.dev_id_h, tracker_1.dev_id_l, tracker_1.dev_channel, RESTART, 1, false);
    }

    else if (b.build.id == keys::RemDevValve_2) {
      /* Включение/Выключение клапана */
      send_lora(tracker_2.dev_id_set, tracker_2.dev_id_h, tracker_2.dev_id_l, tracker_2.dev_channel, VALVE_STATE, b.build.value, true);
    } else if (b.build.id == keys::btn_servo_min_2) {
      /* Установить минимальный угол сервопривода */
      send_lora(tracker_2.dev_id_set, tracker_2.dev_id_h, tracker_2.dev_id_l, tracker_2.dev_channel, SRV_ANGLE, -361, true);
    } else if (b.build.id == keys::btn_servo_max_2) {
      /* Установить максимальный угол сервопривода */
      send_lora(tracker_2.dev_id_set, tracker_2.dev_id_h, tracker_2.dev_id_l, tracker_2.dev_channel, SRV_ANGLE, 361, true);
    } else if (b.build.id == keys::btn_remote_restart_2) {
      /* Перезагрузить удаленный трекер */
      send_lora(tracker_2.dev_id_set, tracker_2.dev_id_h, tracker_2.dev_id_l, tracker_2.dev_channel, RESTART, 1, false);
    }

    else if (b.build.id == keys::RemDevValve_3) {
      /* Включение/Выключение клапана */
      send_lora(tracker_3.dev_id_set, tracker_3.dev_id_h, tracker_3.dev_id_l, tracker_3.dev_channel, VALVE_STATE, b.build.value, true);
    } else if (b.build.id == keys::btn_servo_min_3) {
      /* Установить минимальный угол сервопривода */
      send_lora(tracker_3.dev_id_set, tracker_3.dev_id_h, tracker_3.dev_id_l, tracker_3.dev_channel, SRV_ANGLE, -361, true);
    } else if (b.build.id == keys::btn_servo_max_3) {
      /* Установить максимальный угол сервопривода */
      send_lora(tracker_3.dev_id_set, tracker_3.dev_id_h, tracker_3.dev_id_l, tracker_3.dev_channel, SRV_ANGLE, 361, true);
    } else if (b.build.id == keys::btn_remote_restart_3) {
      /* Перезагрузить удаленный трекер */
      send_lora(tracker_3.dev_id_set, tracker_3.dev_id_h, tracker_3.dev_id_l, tracker_3.dev_channel, RESTART, 1, false);
    }

    else {
      db.update();
      reConfig_LoRa();
    }
  }


  /* Навигационные данные базы */
  b.Label(keys::BaseName, "BASE Name");
  b.Label(keys::LocalData, "Time | Data", "No Data, wait...", sets::Colors::Pink);
  if (b.beginMenu("Navigation Data (Local)")) {
    if (b.beginGroup("")) {
      b.Label(-1, "", "Local Navigation Data", sets::Colors::Red);
      b.Label(keys::LocalLatitude, "Latitude, deg", "-", sets::Colors::Blue);
      b.Label(keys::LocalLongitude, "Longitude, deg", "-", sets::Colors::Blue);
      b.Label(keys::LocalAltitude, "Altitude, m", "-", sets::Colors::Blue);
      b.Label(keys::LocalSpeed, "Speed, m/s", " -", sets::Colors::Red);
      b.Label(keys::LocalCourse, "Course, deg", "-", sets::Colors::Red);
      b.Label(keys::LocalNumSatellites, "Satellites", "-", sets::Colors::Yellow);
      b.Label(keys::LocalHDOP, "HDOP, m", "-", sets::Colors::Yellow);
      b.endGroup();
    }
    b.endMenu();
  }

  /* Блок данных Tracker 1 */
  if (b.beginMenu("Tracker 1")) {
    if (b.beginGroup("")) {
      b.Label(-1, "", "TRACKER 1", sets::Colors::Red);
      b.Label(keys::RemDevID_1, "Device (ID-HL-Ch)", "-", sets::Colors::Pink);
      b.Label(keys::RemLatitude_1, "Latitude, deg", "-", sets::Colors::Blue);
      b.Label(keys::RemLongitude_1, "Longitude, deg", "-", sets::Colors::Blue);
      b.Label(keys::RemAltitude_1, "Altitude, m", "-", sets::Colors::Blue);
      b.Label(keys::RemDistance_1, "Distance, m", "-", sets::Colors::Blue);
      b.Label(keys::RemSpeed_1, "Speed, m/s", "-", sets::Colors::Red);
      b.Label(keys::RemCourse_1, "Course, deg", "-", sets::Colors::Red);
      b.Label(keys::RemNumSatellites_1, "Satellites", "-", sets::Colors::Yellow);
      b.Label(keys::RemHDOP_1, "HDOP, m", "-", sets::Colors::Yellow);
      b.endGroup();
    }
    /* Кнопки */
    b.Switch(keys::RemDevValve_1, "Valve OFF/ON");
    b.Label(keys::RemDevServo_1, "Servo, deg", "-", sets::Colors::Orange);
    if (b.beginButtons()) {
      b.Button(keys::btn_servo_min_1, "Servo Min", sets::Colors::Blue);
      b.Button(keys::btn_servo_max_1, "Servo Max", sets::Colors::Blue);
      b.endButtons();
    }
    if (b.beginButtons()) {
      b.Button(keys::btn_remote_restart_1, "Restart", sets::Colors::Red);
      b.endButtons();
    }

    b.endMenu();
  }

  /* Блок данных Tracker 2 */
  if (b.beginMenu("Tracker 2")) {
    if (b.beginGroup("")) {
      b.Label(-1, "", "TRACKER 2", sets::Colors::Red);
      b.Label(keys::RemDevID_2, "Device (ID-HL-Ch)", "-", sets::Colors::Pink);
      b.Label(keys::RemLatitude_2, "Latitude, deg", "-", sets::Colors::Blue);
      b.Label(keys::RemLongitude_2, "Longitude, deg", "-", sets::Colors::Blue);
      b.Label(keys::RemAltitude_2, "Altitude, m", "-", sets::Colors::Blue);
      b.Label(keys::RemDistance_2, "Distance, m", "-", sets::Colors::Blue);
      b.Label(keys::RemSpeed_2, "Speed, m/s", "-", sets::Colors::Red);
      b.Label(keys::RemCourse_2, "Course, deg", "-", sets::Colors::Red);
      b.Label(keys::RemNumSatellites_2, "Satellites", "-", sets::Colors::Yellow);
      b.Label(keys::RemHDOP_2, "HDOP, m", "-", sets::Colors::Yellow);
      b.endGroup();
    }
    /* Кнопки */
    b.Switch(keys::RemDevValve_2, "Valve OFF/ON");
    b.Label(keys::RemDevServo_2, "Servo, deg", "-", sets::Colors::Orange);
    if (b.beginButtons()) {
      b.Button(keys::btn_servo_min_2, "Servo Min", sets::Colors::Blue);
      b.Button(keys::btn_servo_max_2, "Servo Max", sets::Colors::Blue);
      b.endButtons();
    }
    if (b.beginButtons()) {
      b.Button(keys::btn_remote_restart_2, "Restart", sets::Colors::Red);
      b.endButtons();
    }

    b.endMenu();
  }

  /* Блок данных Tracker 3 */
  if (b.beginMenu("Tracker 3")) {
    if (b.beginGroup("")) {
      b.Label(-1, "", "TRACKER 3", sets::Colors::Red);
      b.Label(keys::RemDevID_3, "Device (ID-HL-Ch)", "-", sets::Colors::Pink);
      b.Label(keys::RemLatitude_3, "Latitude, deg", "-", sets::Colors::Blue);
      b.Label(keys::RemLongitude_3, "Longitude, deg", "-", sets::Colors::Blue);
      b.Label(keys::RemAltitude_3, "Altitude, m", "-", sets::Colors::Blue);
      b.Label(keys::RemDistance_3, "Distance, m", "-", sets::Colors::Blue);
      b.Label(keys::RemSpeed_3, "Speed, m/s", "-", sets::Colors::Red);
      b.Label(keys::RemCourse_3, "Course, deg", "-", sets::Colors::Red);
      b.Label(keys::RemNumSatellites_3, "Satellites", "-", sets::Colors::Yellow);
      b.Label(keys::RemHDOP_3, "HDOP, m", "-", sets::Colors::Yellow);
      b.endGroup();
    }
    /* Кнопки */
    b.Switch(keys::RemDevValve_3, "Valve OFF/ON");
    b.Label(keys::RemDevServo_3, "Servo, deg", "-", sets::Colors::Orange);
    if (b.beginButtons()) {
      b.Button(keys::btn_servo_min_3, "Servo Min", sets::Colors::Blue);
      b.Button(keys::btn_servo_max_3, "Servo Max", sets::Colors::Blue);
      b.endButtons();
    }
    if (b.beginButtons()) {
      b.Button(keys::btn_remote_restart_3, "Restart", sets::Colors::Red);
      b.endButtons();
    }

    b.endMenu();
  }

  /* Настройки устройства */
  if (b.beginMenu("SETTINGS")) {
    /* Общие настройки */
    if (b.beginGroup("")) {
      b.Label(-1, "", "COMMON", sets::Colors::Red);
      b.Input(keys::BaseName, "BASE Name");
      b.Switch(keys::BaseWiFiMode, "AP+STA Mode");
      b.Input(keys::BaseStaSSID, "STA SSID");
      b.Input(keys::BaseStaPSK, "STA Password");
      b.Input(keys::BaseApSSID, "AP SSID");
      b.Pass(keys::BaseApPSK, "AP Password (min. 8)");
      b.endGroup();
    }

    /* Настройки радио канала */
    if (b.beginGroup("")) {
      b.Label(-1, "", "RADIO", sets::Colors::Red);
      b.Select(keys::BaseTxPower, "Transmit Power", "Maximum;Enhanced;Medium;Minimum");
      b.Select(keys::BaseAirDataRate, "Air Data Rate", "300 b/s;1200 b/s;2400 b/s;4800 b/s;9600 b/s;19200 b/s");
      b.Switch(keys::BaseFixMode, "Fixed Mode");
      b.endGroup();
    }

    if (b.beginGroup("")) {
      b.Label(-1, "", "BASE", sets::Colors::Red);
      b.Slider(keys::BaseID_H, "Address High", 0, 255, 5, "");
      b.Slider(keys::BaseID_L, "Address Low", 0, 255, 5, "");
      b.Slider(keys::BaseChannel, "Radio Channel", 0, 31, 1, "");
      b.endGroup();
    }

    /* Общая информация от устройстве */
    if (b.beginGroup("")) {
      b.Label(-1, "", "INFO", sets::Colors::Red);
      b.Label(keys::BaseSN, "Serial Number");
      b.Label("FW Version", BASE_FW);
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
}


/* Обновление Web интерфейка */
void update(sets::Updater& upd) {
  /* Можно отправить значение по имени (хэшу) виджета */
  upd.update(keys::LocalData, (String)get_time_data(gnss.hour, gnss.minute, gnss.second, gnss.day, gnss.month, gnss.year));

  upd.update(keys::LocalLatitude, String((float)gnss.latitude / 1000000.0, 4));
  upd.update(keys::LocalLongitude, String((float)gnss.longitude / 1000000.0, 4));

  upd.update(keys::LocalAltitude, (float)gnss.altitude / 1000.0f);
  upd.update(keys::LocalSpeed, (float)gnss.speed / 1000.0f);
  upd.update(keys::LocalCourse, (float)gnss.course / 1000.0f);
  upd.update(keys::LocalNumSatellites, (uint8_t)gnss.satellites);
  upd.update(keys::LocalHDOP, (float)gnss.hdop / 10.0f);

  upd.update(keys::RemDevID_1, (String)get_id_data(tracker_1.dev_id_set, tracker_1.dev_id_h, tracker_1.dev_id_l, tracker_1.dev_channel));
  upd.update(keys::RemLatitude_1, String((float)tracker_1.latitude / 1000000.0, 4));
  upd.update(keys::RemLongitude_1, String((float)tracker_1.longitude / 1000000.0, 4));
  upd.update(keys::RemAltitude_1, (float)tracker_1.altitude / 1000.0f);
  upd.update(keys::RemDistance_1, (float)tracker_1.distance);
  upd.update(keys::RemSpeed_1, (float)tracker_1.speed / 1000.0f);
  upd.update(keys::RemCourse_1, (float)tracker_1.course / 1000.0f);
  upd.update(keys::RemNumSatellites_1, (uint8_t)tracker_1.satellites);
  upd.update(keys::RemHDOP_1, (float)tracker_1.hdop / 10.0f);
  upd.update(keys::RemDevValve_1, (bool)tracker_1.valve);
  upd.update(keys::RemDevServo_1, (uint16_t)tracker_1.servo_angle);

  upd.update(keys::RemDevID_2, (String)get_id_data(tracker_2.dev_id_set, tracker_2.dev_id_h, tracker_2.dev_id_l, tracker_2.dev_channel));
  upd.update(keys::RemLatitude_2, String((float)tracker_2.latitude / 1000000.0, 4));
  upd.update(keys::RemLongitude_2, String((float)tracker_2.longitude / 1000000.0, 4));
  upd.update(keys::RemAltitude_2, (float)tracker_2.altitude / 1000.0f);
  upd.update(keys::RemDistance_2, (float)tracker_2.distance);
  upd.update(keys::RemSpeed_2, (float)tracker_2.speed / 1000.0f);
  upd.update(keys::RemCourse_2, (float)tracker_2.course / 1000.0f);
  upd.update(keys::RemNumSatellites_2, (uint8_t)tracker_2.satellites);
  upd.update(keys::RemHDOP_2, (float)tracker_2.hdop / 10.0f);
  upd.update(keys::RemDevValve_2, (bool)tracker_2.valve);
  upd.update(keys::RemDevServo_2, (uint16_t)tracker_2.servo_angle);

  upd.update(keys::RemDevID_3, (String)get_id_data(tracker_3.dev_id_set, tracker_3.dev_id_h, tracker_3.dev_id_l, tracker_3.dev_channel));
  upd.update(keys::RemLatitude_3, String((float)tracker_3.latitude / 1000000.0, 4));
  upd.update(keys::RemLongitude_3, String((float)tracker_3.longitude / 1000000.0, 4));
  upd.update(keys::RemAltitude_3, (float)tracker_3.altitude / 1000.0f);
  upd.update(keys::RemDistance_3, (float)tracker_3.distance);
  upd.update(keys::RemSpeed_3, (float)tracker_3.speed / 1000.0f);
  upd.update(keys::RemCourse_3, (float)tracker_3.course / 1000.0f);
  upd.update(keys::RemNumSatellites_3, (uint8_t)tracker_3.satellites);
  upd.update(keys::RemHDOP_3, (float)tracker_3.hdop / 10.0f);
  upd.update(keys::RemDevValve_3, (bool)tracker_3.valve);
  upd.update(keys::RemDevServo_3, (uint16_t)tracker_3.servo_angle);

  upd.update(keys::BaseTxPower, (uint8_t)db["BaseTxPower"]);
  upd.update(keys::BaseAirDataRate, (uint8_t)db["BaseAirDataRate"]);
  upd.update(keys::BaseFixMode, (bool)db["BaseFixMode"]);
  upd.update(keys::BaseID_H, (uint8_t)db["BaseID_H"]);
  upd.update(keys::BaseID_L, (uint8_t)db["BaseID_L"]);
  upd.update(keys::BaseChannel, (uint8_t)db["BaseChannel"]);

  upd.update(keys::BaseName, (String)db["BaseName"]);
  upd.update(keys::BaseWiFiMode, (bool)db["BaseWiFiMode"]);
  upd.update(keys::BaseStaSSID, (String)db["BaseStaSSID"]);
  upd.update(keys::BaseStaPSK, (String)db["BaseStaPSK"]);
  upd.update(keys::BaseApSSID, (String)db["BaseApSSID"]);
  upd.update(keys::BaseApPSK, (String)db["BaseApPSK"]);
}


/* Инициализация WiFi */
void Init_WiFi(void) {
  if (db["BaseWiFiMode"] == BASE_AP_MODE) {
    /* AP Mode */
    if (!WiFi.mode(WIFI_AP)) {
      DEBUG_PRINT("ER!", "AP | Mode");
      status_led_red = 1;
      status_led_green = 0;
      status_led_blue = 0;
    }
    WiFi.setSleep(WIFI_PS_NONE);
    WiFi.setTxPower(WIFI_POWER_2dBm);
    /* Настройка режима AP */
    IPAddress address, netmask, gateway;
    address.fromString("192.168.108.1");
    netmask.fromString("255.255.255.0");
    gateway.fromString("192.168.108.1");
    if (!WiFi.softAPConfig(address, gateway, netmask)) {
      DEBUG_PRINT("ER!", "AP | softAPConfig");
      status_led_red = 1;
      status_led_green = 0;
      status_led_blue = 0;
    }
    if (!WiFi.softAP(db["BaseApSSID"].toString(), db["BaseApPSK"].toString(), 7, 0, 2)) {
      DEBUG_PRINT("ER!", "Soft AP | Init");
      status_led_red = 1;
      status_led_green = 0;
      status_led_blue = 0;
    }
    DEBUG_PRINT("AP IP", "%s", WiFi.softAPIP().toString().c_str());
  }

  else if (db["BaseWiFiMode"] == BASE_APSTA_MODE) {
    /* STA+AP Mode */
    if (!WiFi.mode(WIFI_AP_STA)) {
      DEBUG_PRINT("ER!", "APSTA | Mode");
      status_led_red = 1;
      status_led_green = 0;
      status_led_blue = 0;
    }
    if (WiFi.setHostname(db["BaseApSSID"].toString().c_str()) == false) { DEBUG_PRINT("ER!", "STA setHostname"); }
    WiFi.setSleep(WIFI_PS_NONE);
    WiFi.setTxPower(WIFI_POWER_2dBm);
    WiFi.begin(db["BaseStaSSID"].toString(), db["BaseStaPSK"].toString());
    uint8_t tries = 10;
    while (WiFi.status() != WL_CONNECTED) {
      delay(1000);
      if (!--tries) break;
      DEBUG_PRINT("Tries", "...");
    }
    DEBUG_PRINT("STA IP", "%s", WiFi.localIP().toString().c_str());

    IPAddress address, netmask, gateway;
    address.fromString("192.168.108.1");
    netmask.fromString("255.255.255.0");
    gateway.fromString("192.168.108.1");
    if (!WiFi.softAPConfig(address, gateway, netmask)) {
      DEBUG_PRINT("ER!", "Soft AP | softAPConfig");
      status_led_red = 1;
      status_led_green = 0;
      status_led_blue = 0;
    }
    if (!WiFi.softAP(db["BaseApSSID"].toString(), db["BaseApPSK"].toString(), 7, 0, 2)) {
      DEBUG_PRINT("ER!", "Soft AP | Init");
      status_led_red = 1;
      status_led_green = 0;
      status_led_blue = 0;
    }
    DEBUG_PRINT("AP IP", "%s", WiFi.softAPIP().toString().c_str());
  }

  BASE.begin();
  BASE.onBuild(build);
  BASE.onUpdate(update);

  DEBUG_PRINT("OK!", "Init WiFi");
}
