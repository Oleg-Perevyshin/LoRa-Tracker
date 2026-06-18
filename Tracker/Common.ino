/* Вспомогательные функции */
#include "esp_mac.h"


/************************************************************/
/* Перезагрузка модуля WiFi */
void restart(void) {
  DEBUG_PRINT("OK!", "Restart...");
  ESP.restart();
}


/************************************************************/
/* Действие при фатальной ошибке */
void fatal_error(const char *value) {
  DEBUG_PRINT("Fatal Error", "%s", value);
  delay(30000);
  restart();
}


/************************************************************/
/* Расчет контрольной суммы CRC8 */
/* CRC-8/MAXIM */
uint8_t get_crc_8(const char *data, size_t len_data) {
  uint8_t crc = 0x00;
  size_t len;
  if (len_data == NULL) {
    len = strlen(data);
  } else {
    len = len_data;
  }
  while (len--) {
    byte extract = *data++;
    for (byte i = 8; i; i--) {
      byte sum = (crc ^ extract) & 0x01;
      crc >>= 1;
      if (sum)
        crc ^= 0x8C;
      extract >>= 1;
    }
  }
  return crc;
}


/************************************************************/
/* Генерация серийного номера устройства (пример 6BD3AE3C0818) */
String get_serial_number() {
  uint8_t mac_addr[6];
  esp_efuse_mac_get_default(mac_addr);
  char sn_data[32];
  sprintf(sn_data, "%02X%02X%02X%02X%02X%02X", mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
  return String(sn_data);
}


/************************************************************/
/* Генерация имени точки доступа (пример Tracker-016C10) */
String get_ap_name(const uint8_t dev_id_h, const uint8_t dev_id_l, const uint8_t dev_rf_channel) {
  char buffer[32];
  uint8_t mac_addr[6];
  esp_efuse_mac_get_default(mac_addr);
  sprintf(buffer, "TTracker-%02X%02X%02X-%02X%02X%02X%02X%02X%02X",
          dev_id_h, dev_id_l, dev_rf_channel, mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
  return String(buffer);
}


/************************************************************/
/* Генерация имени устройства (пример Sensor-016C10) */
String get_dev_name(const uint8_t dev_id_h, const uint8_t dev_id_l, const uint8_t dev_rf_channel) {
  char buffer[32];
  sprintf(buffer, "Tracker-%02X%02X-%02X", dev_id_h, dev_id_l, dev_rf_channel);
  return String(buffer);
}


/************************************************************/
/* Генерация ID данных */
String get_id_data(const uint8_t id_set, const uint8_t id_h, const uint8_t id_l, const uint8_t channel) {
  char buffer[32];
  sprintf(buffer, "%d-%02X%02X-%02X", id_set, id_h, id_l, channel);
  return String(buffer);
}


/************************************************************/
/* Генерация строки с временем и датой */
String get_time_data(void) {
  char buffer[32];
  sprintf(buffer, "%02d:%02d:%02d | %02d/%02d/%04d",
          gnss.hour, gnss.minute, gnss.second,
          gnss.day, gnss.month, gnss.year);
  return String(buffer);
}


/************************************************************/
/* Текущий размер доступной кучи */
String get_free_heap_size(void) {
  String freeHeapSize;
  freeHeapSize = String(ESP.getFreeHeap());
  return freeHeapSize;
}


/************************************************************/
/* Проверяем, что значение является числом */
bool isValidNumber(const String &value) {
  if (value.toInt() == 0) {
    return false;
  } else {
    return true;
  }
}


/************************************************************/
/* Проверяем, что значение является не пустой строкой */
bool isValidString(String value) {
  return value.length() > 0;
}


/************************************************************/
/* Проверяем, что пароль более 7 символов */
bool isValidPassword(String value) {
  return value.length() > 7;
}


/************************************************************/
String encrypt_key = "MySecretKey";
// char* encrypt_key = "MySecretKey";
/* Функция шифрования строки */
String encryptString(String input, String key) {
  String output = "";
  for (int i = 0; i < input.length(); i++) {
    char c = input.charAt(i);
    int keyIndex = i % key.length();
    c = (c + key.charAt(keyIndex)) % 126;
    output += c;
  }
  return output;
}

/* Функция шифрования строки */
char *encryptString(char *input, char *key) {
  int inputLen = strlen(input);
  int keyLen = strlen(key);
  char *output = (char *)malloc((inputLen + 1) * sizeof(char));
  for (int i = 0; i < inputLen; i++) {
    char c = input[i];
    int keyIndex = i % keyLen;
    c = (c + key[keyIndex]) % 126;
    output[i] = c;
  }
  output[inputLen] = '\0';

  return output;
}

/* Функция расшифрования строки */
String decryptString(String input, String key) {
  String output = "";
  for (int i = 0; i < input.length(); i++) {
    char c = input.charAt(i);
    int keyIndex = i % key.length();
    c = (c - key.charAt(keyIndex) + 126) % 126;
    output += c;
  }
  return output;
}

/* Функция расшифрования строки */
char *decryptString(char *input, char *key) {
  int inputLen = strlen(input);
  int keyLen = strlen(key);
  char *output = (char *)malloc((inputLen + 1) * sizeof(char));
  for (int i = 0; i < inputLen; i++) {
    char c = input[i];
    int keyIndex = i % keyLen;
    c = (c - key[keyIndex] + 126) % 126;
    output[i] = c;
  }
  output[inputLen] = '\0';

  return output;
}