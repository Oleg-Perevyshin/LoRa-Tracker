/* Работа с файловой системой и настройками */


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

  db.init(keys::DevName, (String)get_dev_name(DEV_LORA_H, DEV_LORA_L, DEV_LORA_CH));
  db.init(keys::DevSN, (String)get_serial_number());

  db.init(keys::DevApSSID, (String)get_ap_name(DEV_LORA_H, DEV_LORA_L, DEV_LORA_CH));
  db.init(keys::DevApPSK, (String) "");

  db.init(keys::DevTxPower, (uint8_t)DEV_POWER);
  db.init(keys::DevAirDataRate, (uint8_t)DEV_ADR);
  db.init(keys::DevFixMode, (bool)DEV_TX_MODE);
  db.init(keys::DevID_Set, (uint8_t)DEV_ID_SET);
  db.init(keys::DevLoRa_H, (uint8_t)DEV_LORA_H);
  db.init(keys::DevLoRa_L, (uint8_t)DEV_LORA_L);
  db.init(keys::DevLoRa_Ch, (uint8_t)DEV_LORA_CH);
  db.init(keys::BaseLoRa_H, (uint8_t)BASE_LORA_H);
  db.init(keys::BaseLoRa_L, (uint8_t)BASE_LORA_L);
  db.init(keys::BaseLoRa_Ch, (uint8_t)BASE_LORA_CH);
  db.init(keys::DevSendTime, (uint8_t)DEV_SEND_TIME);

  db.init(keys::DevServo_1_min, (int16_t)DEV_SRV_1_MIN);
  db.init(keys::DevServo_1_max, (int16_t)DEV_SRV_1_MAX);


  db.update();
  DEBUG_PRINT("OK!", "Init Config");
  delay(100);
}
