/* Вспомогательные функции */
#include "esp_mac.h"

/* Перезагрузка модуля WiFi */
void restart(void) {
  if (LittleFS.begin()) {
    LittleFS.end();
    DEBUG_PRINT("LittleFS", "unMounted");
  }
  DEBUG_PRINT("OK!", "Restart...");
  ESP.restart();
}

/* Действие при фатальной ошибке */
void fatal_error(const char *value) {
  DEBUG_PRINT("Fatal Error", "%s", value);
  delay(15000);
  restart();
}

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

/* Генерация серийного номера устройства (пример 016C1023-6BD3AE3C0818:64) */
String get_serial_number() {
  uint8_t mac_addr[6];
  esp_efuse_mac_get_default(mac_addr);
  char sn_data[13];
  sprintf(sn_data, "%02X%02X%02X%02X%02X%02X", mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
  return String(sn_data);
}

/* Генерация имени точки доступа (пример AP-016C10) */
String get_ap_name(const uint8_t base_id_h, const uint8_t base_id_l, const uint8_t base_channel) {
  char buffer[32];
  uint8_t mac_addr[6];
  esp_efuse_mac_get_default(mac_addr);
  sprintf(buffer, "TBase-%02X%02X%02X-%02X%02X%02X%02X%02X%02X",
          base_id_h, base_id_l, base_channel, mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
  return String(buffer);
}

/* Генерация имени устройства (пример Sensor-016C10) */
String get_dev_name(const uint8_t base_id_h, const uint8_t base_id_l, const uint8_t base_channel) {
  char buffer[17];
  sprintf(buffer, "Base-%02X%02X-%02X", base_id_h, base_id_l, base_channel);
  return String(buffer);
}

/* Генерация ID данных */
String get_id_data(const uint8_t id_set, const uint8_t id_h, const uint8_t id_l, const uint8_t channel) {
  char buffer[32];
  sprintf(buffer, "%d-%02X%02X-%02X", id_set, id_h, id_l, channel);
  return String(buffer);
}

/* Генерация строки с временем и датой */
String get_time_data(const uint8_t gnss_hour, const uint8_t gnss_minute, const uint8_t gnss_second, const uint8_t gnss_day, const uint8_t gnss_month, const uint16_t gnss_year) {
  char buffer[22];
  sprintf(buffer, "%02d:%02d:%02d | %02d/%02d/%04d",
          gnss_hour, gnss_minute, gnss_second,
          gnss_day, gnss_month, gnss_year);
  return String(buffer);
}


/* Текущий размер доступной кучи */
String get_free_heap_size(void) {
  String freeHeapSize;
  freeHeapSize = String(ESP.getFreeHeap());
  return freeHeapSize;
}

/* Расчет расстояния между 2-мя точками пространства */
#define RAD 6372795  // Радиус Земли в метрах
float calculate_distance(float llat1, float llong1, float height1, float llat2, float llong2, float height2) {
  /* Преобразование широты и долготы из градусов в радианы */
  float lat1 = radians(llat1);
  float lat2 = radians(llat2);
  float long1 = radians(llong1);
  float long2 = radians(llong2);

  /* Вычисление косинусов и синусов широт */
  float cl1 = cos(lat1);
  float cl2 = cos(lat2);
  float sl1 = sin(lat1);
  float sl2 = sin(lat2);

  /* Вычисление разницы долгот */
  float delta = long2 - long1;
  float cdelta = cos(delta);
  float sdelta = sin(delta);

  /* Вычисление компонент расстояния */
  float y = sqrt(pow(cl2 * sdelta, 2) + pow(cl1 * sl2 - sl1 * cl2 * cdelta, 2));
  float x = sl1 * sl2 + cl1 * cl2 * cdelta;

  /* Вычисление угла расстояния */
  float ad = atan2(y, x);
  float dist = ad * RAD;  // Расстояние по поверхности Земли в метрах

  /* Вычисление разницы высот */
  float heightDifference = height2 - height1;

  /* Итоговое расстояние с учетом высоты */
  return hypot(dist, heightDifference);
}



/************************************************************/
/* Проверяем, что пароль более 7 символов */
bool isValidPassword(String value) {
  return value.length() >= 8;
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