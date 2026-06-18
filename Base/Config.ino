


/************************************************************/
/* Инициализация параметров и переменных */
void Init_Config(void) {
  /* Инициализация файловой системы */
  db.setTimeout(2500);
  if (LittleFS.begin() == false) {
    DEBUG_PRINT("ER!", "Init_Config | LittleFS.begin");
    if (LittleFS.format() == false) {
      fatal_error("Init_Config | LittleFS.format");
    }
  }
  /* Прочитать данные из файла */
  db.begin();

  db.init(keys::BaseName, (String)get_dev_name(BASE_ADDR_H, BASE_ADDR_L, BASE_CHANNEL));
  db.init(keys::BaseSN, (String)get_serial_number());

  db.init(keys::BaseWiFiMode, (bool)BASE_APSTA_MODE);
  db.init(keys::BaseStaSSID, (String) "PAS-Net");
  db.init(keys::BaseStaPSK, (String) "MCMega2005!");
  db.init(keys::BaseApSSID, (String)get_ap_name(BASE_ADDR_H, BASE_ADDR_L, BASE_CHANNEL));
  db.init(keys::BaseApPSK, (String) "");

  db.init(keys::BaseTxPower, (uint8_t)BASE_POWER);
  db.init(keys::BaseAirDataRate, (uint8_t)BASE_ADR);
  db.init(keys::BaseFixMode, (bool)BASE_TX_MODE);
  db.init(keys::BaseID_H, (uint8_t)BASE_ADDR_H);
  db.init(keys::BaseID_L, (uint8_t)BASE_ADDR_L);
  db.init(keys::BaseChannel, (uint8_t)BASE_CHANNEL);

  db.update();
  DEBUG_PRINT("OK!", "Init Config");
  delay(100);
}
