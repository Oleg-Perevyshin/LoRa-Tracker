
// ESP32S2 usb cdc on boot on, usb dfu on boot off, upload mode internal usb.

const int LORA_PIN_M0 = 1;   // Подключаем к EBYTE M0
const int LORA_PIN_M1 = 2;   // Подключаем к EBYTE M1
const int LORA_PIN_TX = 3;   // Подключаем к EBYTE Rx
const int LORA_PIN_RX = 4;   // Подключаем к EBYTE Tx
const int LORA_PIN_AUX = 5;  // Подключаем к EBYTE AUX


HardwareSerial LoRa_Serial(1);
EBYTE LoRa(&LoRa_Serial, LORA_PIN_M0, LORA_PIN_M1, LORA_PIN_AUX);

/* Инициализация LoRa */
void Init_LoRa(void) {
  do {
    LoRa_Serial.begin(9600, SERIAL_8N1, LORA_PIN_RX, LORA_PIN_TX);
  } while (!LoRa_Serial);
  if (LoRa.init() == false) { fatal_error("LoRa Init"); }            // Инициализация модуль
  LoRa.SetAddressH(db["BaseID_H"].toInt());                          // Установка старшего байта адреса устройства
  LoRa.SetAddressL(db["BaseID_L"].toInt());                          // Установка младшего байта адреса устройства
  LoRa.SetChannel(db["BaseChannel"].toInt());                        // Установка частотного канала устройства
  LoRa.SetParityBit(PB_8N1);                                         // Установка параметров бита четности
  LoRa.SetUARTBaudRate(UDR_9600);                                    // Установка скорости передачи по UART
  LoRa.SetAirDataRate(getSpeed(db["BaseAirDataRate"]));              // Установка скорости передачи по радио каналу
  LoRa.SetTxMode(getFixMode(db["BaseFixMode"]));                     // Установка фиксированного режима передачи
  LoRa.SetPullupMode(OPT_IOPUSHPULL);                                // Настройка пинов как IO с подтяжкой
  LoRa.SetWORTiming(OPT_WAKEUP250);                                  // Wake Up на 250ms
  LoRa.SetFECMode(OPT_FECENABLE);                                    // Установка режима коррекции ошибок
  LoRa.SetTransmitPower(getPower(db["BaseTxPower"]));                // Установка мощности передатчика
  LoRa.SaveParameters(PERMANENT);                                    // Сохраняем настройки
  DEBUG_PRINT("LoRa Config", "%s", LoRa.PrintParameters().c_str());  // Выводим настройки модуля
  DEBUG_PRINT("OK!", "Init LoRa");
  delay(100);
}

/************************************************************/
enum PACKET_TYPE {
  MAIN_DATA = 0,     // Основной пакет (навигационные данные и положение сервоприводов)
  COMMAND_DATA = 1,  // Пакет с аргументом и значением
  CB_DATA = 2,       // CallBack
};

/* Структуры для получения данных */
#pragma pack(push, 1)
typedef struct DATA_t {
  uint8_t data[55];  // Данные
  uint8_t crc;       // Контрольная сумма всех данных без поля CRC
};

typedef struct HEADER_t {
  uint8_t type;  // Тип пакета
  uint8_t size;  // Размер пакета
};

typedef struct RX_PACKET {
  HEADER_t header;  // Заголовок
  DATA_t payload;   // Данные
};
#pragma pack(pop)


/* Задача получения и обработки пакета */
void Task_LoRaReceiver(void) {
  if (LoRa_Serial.available()) {
    /* Данные доступны, инициализируем переменные и обрабатываем пакет */
    uint8_t packet_type = 0;
    uint8_t packet_size = 0;
    uint8_t payload_size = 0;
    uint8_t payload_crc = 0;
    uint8_t calculated_crc = 0;

    /* Обрабатываем данные */
    RX_PACKET packet;
    /* Читаем и проверяем тип пакета и размер */
    if (LoRa.GetStruct(&packet.header, sizeof(HEADER_t))) {
      packet_type = packet.header.type;
      packet_size = packet.header.size;
      if (packet_type > sizeof(PACKET_TYPE) || packet_size > 58) {
        DEBUG_PRINT("ER!", "Data Pack Type or Size");
        goto final;
      }
      payload_size = packet_size - sizeof(HEADER_t) - sizeof(packet.payload.crc);
      if (LoRa.GetTxMode() == OPT_FMENABLE) { payload_size -= 3; }
    } else {
      DEBUG_PRINT("ER!", "Read Header");
      goto final;
    }

    /* Читаем полезные данные */
    if (LoRa.GetStruct(&packet.payload.data, payload_size) == 0) {
      DEBUG_PRINT("ER!", "Read Payload");
      goto final;
    }

    /* Читаем CRC и сравниваем с расчетным */
    if (LoRa.GetStruct(&packet.payload.crc, sizeof(packet.payload.crc))) {
      payload_crc = packet.payload.crc;
      calculated_crc = get_crc_8((const char*)&packet.payload.data, payload_size);
      if (payload_crc != calculated_crc) {
        DEBUG_PRINT("ER!", "CRC Don't Match");
        goto final;
      }
    } else {
      DEBUG_PRINT("ER!", "Read CRC");
      goto final;
    }

    /* Определяем тип пакета и обрабатываем данные */
    switch (packet_type) {
      case MAIN_DATA:
        /* Получили основной пакет данных, копируем и вычисляем расстояние */
        memcpy(&tracker_temp, &packet.payload.data, payload_size);
        tracker_temp.distance = calculate_distance(gnss.latitude / 1000000.0f, gnss.longitude / 1000000.0f, gnss.altitude / 1000.0f,
                                                   tracker_temp.latitude / 1000000.0f, tracker_temp.longitude / 1000000.0f, tracker_temp.altitude / 1000.0f);
        if (tracker_temp.dev_id_set == 1) {
          memcpy(&tracker_1, &tracker_temp, payload_size);
          tracker_1.distance = tracker_temp.distance;
        } else if (tracker_temp.dev_id_set == 2) {
          memcpy(&tracker_2, &tracker_temp, payload_size);
          tracker_2.distance = tracker_temp.distance;
        } else if (tracker_temp.dev_id_set == 3) {
          memcpy(&tracker_3, &tracker_temp, payload_size);
          tracker_3.distance = tracker_temp.distance;
        }
        /* Выводим для теста */
        char buf_data[256];
        snprintf(buf_data, sizeof(buf_data),
                 "%s > Base || LAT: %.4f, LNG: %.4f, ALT: %.2f, DIST: %.1f | SPD: %.1f, CRS: %.1f | NST: %d, HDOP: %.1f | V1: %d, S1: %d",
                 get_id_data(tracker_temp.dev_id_set, tracker_temp.dev_id_h, tracker_temp.dev_id_l, tracker_temp.dev_channel),
                 tracker_temp.latitude / 1000000.0f, tracker_temp.longitude / 1000000.0f, tracker_temp.altitude / 1000.0f, tracker_temp.distance,
                 tracker_temp.speed / 1000.0f, tracker_temp.course / 1000.0f,
                 tracker_temp.satellites, tracker_temp.hdop / 10.0f,
                 tracker_temp.valve, tracker_temp.servo_angle);
        DEBUG_PRINT("Received Main Data", "%s", buf_data);
        break;
      case CB_DATA:
        DEBUG_PRINT("Received Callback Data", "");
        break;
      default:
        DEBUG_PRINT("ER!", "Unknown Data Type");
        goto final;
    }

final:
    LoRa.flush();
  }
}

/************************************************************/
/* Структура пакета для агрумента и значения (использовать только в режиме Fixed) */
#pragma pack(push, 1)
typedef struct TX_HEADER_t {
  uint8_t target_id_h;     // Целевой старший байт удаленного устройства
  uint8_t target_id_l;     // Целевой младший байт удаленного устройства
  uint8_t target_channel;  // Целевой частотный канал удаленного устройства
  uint8_t type;            // Тип пакета
  uint8_t size;            // Размер пакета
};

typedef struct TX_DATA_t {
  uint8_t id;       // ID
  uint8_t command;  // Команда
  int16_t value;    // Значение
  bool cb_flag;     // Флаг Callback (1 - пакет с подтверждением)
  uint8_t crc;      // Контрольная сумма структуры
};

typedef struct TX_COMMAND_PACKET {
  TX_HEADER_t header;
  TX_DATA_t data;
};
#pragma pack(pop)

/* Отправка команды на удаленное устройство */
void send_lora(const uint8_t id, const uint8_t id_h, const uint8_t id_l, const uint8_t channel, const uint8_t command, const int16_t value, const bool cb_flag) {
  /* Собираем структуру */
  if (LoRa.GetTxMode() != OPT_FMENABLE) {
    DEBUG_PRINT("ER!", "Unable to Send Data, Change the Transmission Mode");
    return;
  }

  TX_COMMAND_PACKET cmd;
  cmd.header.target_id_h = id_h;
  cmd.header.target_id_l = id_l;
  cmd.header.target_channel = channel;
  cmd.header.type = COMMAND_DATA;
  cmd.header.size = sizeof(TX_COMMAND_PACKET);
  cmd.data.id = id;
  cmd.data.command = command;
  cmd.data.value = value;
  cmd.data.cb_flag = cb_flag;
  cmd.data.crc = get_crc_8((const char*)&cmd.data, (sizeof(TX_DATA_t) - sizeof(cmd.data.crc)));

  /* Отправляем пакет */
  if (LoRa.SendStruct(&cmd, sizeof(TX_COMMAND_PACKET))) {
    char buf_data[256];
    snprintf(buf_data, sizeof(buf_data),
             "Base > %s || Arg: %d, Val: %d, Callback: %d || CRC: %02X",
             get_id_data(cmd.data.id, cmd.header.target_id_h, cmd.header.target_id_l, cmd.header.target_channel),
             cmd.data.command, cmd.data.value, cmd.data.cb_flag,
             cmd.data.crc);
    DEBUG_PRINT("Sended Command Data", "%s", buf_data);
  } else {
    DEBUG_PRINT("ER!", "Sended Command Data");
  }
}

/************************************************************/
/* Преобразуем значение UI в значение перечисления */
SPED getSpeed(const uint8_t& value) {
  if (value == 0) {
    return ADR_300;  // 0.3 kb/s
  } else if (value == 1) {
    return ADR_1200;  // 1.2 kb/s
  } else if (value == 2) {
    return ADR_2400;  // 2.4 kb/s
  } else if (value == 3) {
    return ADR_4800;  // 4.8 kb/s
  } else if (value == 4) {
    return ADR_9600;  // 9.6 kb/s
  } else if (value == 5) {
    return ADR_19200;  // 19.2 kb/s
  } else {
    return ADR_300;  // 0.3 kb/s
  }
}

/* Преобразуем значение UI в значение перечисления */
OPTION getFixMode(const bool& value) {
  if (value == 0) {
    return OPT_FMDISABLE;
  } else {
    return OPT_FMENABLE;
  }
}

/* Преобразуем значение UI в значение перечисления */
OPTION getPower(const uint8_t& value) {
  if (value == 0) {
    return OPT_TP33;
  } else if (value == 1) {
    return OPT_TP30;
  } else if (value == 2) {
    return OPT_TP27;
  } else if (value == 3) {
    return OPT_TP24;
  } else {
    return OPT_TP24;
  }
}


/************************************************************/
/* Перезапись настроек LoRa */
void reConfig_LoRa(void) {
  LoRa.SetAddressH(db["BaseID_H"].toInt());                          // Установка старшего байта адреса устройства
  LoRa.SetAddressL(db["BaseID_L"].toInt());                          // Установка младшего байта адреса устройства
  LoRa.SetChannel(db["BaseChannel"].toInt());                        // Установка частотного канала устройства
  LoRa.SetParityBit(PB_8N1);                                         // Установка параметров бита четности
  LoRa.SetUARTBaudRate(UDR_9600);                                    // Установка скорости передачи по UART
  LoRa.SetAirDataRate(getSpeed(db["BaseAirDataRate"]));              // Установка скорости передачи по радио каналу
  LoRa.SetTxMode(getFixMode(db["BaseFixMode"]));                     // Установка режима передачи
  LoRa.SetPullupMode(OPT_IOPUSHPULL);                                // Настройка пинов как IO с подтяжкой
  LoRa.SetWORTiming(OPT_WAKEUP250);                                  // Wake Up на 250ms
  LoRa.SetFECMode(OPT_FECENABLE);                                    // Установка режима коррекции ошибок
  LoRa.SetTransmitPower(getPower(db["BaseTxPower"]));                // Установка мощности передатчика
  LoRa.SaveParameters(PERMANENT);                                    // Сохраняем настройки
  DEBUG_PRINT("LoRa Config", "%s", LoRa.PrintParameters().c_str());  // Выводим настройки модуля
}
