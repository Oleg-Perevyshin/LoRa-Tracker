/*
  https://github.com/KrisKasprzak/EBYTE
*/

const int LORA_PIN_M0 = 1;   // Подключаем к EBYTE M0
const int LORA_PIN_M1 = 2;   // Подключаем к EBYTE M1
const int LORA_PIN_TX = 3;   // Подключаем к EBYTE Rx
const int LORA_PIN_RX = 4;   // Подключаем к EBYTE Tx
const int LORA_PIN_AUX = 5;  // Подключаем к EBYTE AUX


/************************************************************/
/* Инициализация порта и модуля LoRa */
HardwareSerial LoRa_Serial(1);
EBYTE LoRa(&LoRa_Serial, LORA_PIN_M0, LORA_PIN_M1, LORA_PIN_AUX);

/* Инициализация LoRa */
void Init_LoRa(void) {
  do {
    LoRa_Serial.begin(9600, SERIAL_8N1, LORA_PIN_RX, LORA_PIN_TX);
  } while (!LoRa_Serial);

  if (LoRa.init() == false) { fatal_error("LoRa Init"); }

  LoRa.SetAddressH(db[keys::DevLoRa_H].toInt());            // Установка старшего байта адреса устройства
  LoRa.SetAddressL(db[keys::DevLoRa_L].toInt());            // Установка младшего байта адреса устройства
  LoRa.SetChannel(db[keys::BaseLoRa_Ch].toInt());           // Установка частотного канала устройства
  LoRa.SetParityBit(PB_8N1);                                // Установка параметров бита четности
  LoRa.SetUARTBaudRate(UDR_9600);                           // Установка скорости передачи по UART
  LoRa.SetAirDataRate(getSpeed(db[keys::DevAirDataRate]));  // Установка скорости передачи по радио каналу
  LoRa.SetTxMode(getFixMode(db[keys::DevFixMode]));         // Установка фиксированного режима передачи
  LoRa.SetPullupMode(OPT_IOPUSHPULL);                       // Настройка пинов как IO с подтяжкой
  LoRa.SetWORTiming(OPT_WAKEUP250);                         // Wake Up на 250ms
  LoRa.SetFECMode(OPT_FECENABLE);                           // Установка режима коррекции ошибок
  LoRa.SetTransmitPower(getPower(db[keys::DevTxPower]));    // Установка мощности передатчика
  LoRa.SaveParameters(PERMANENT);                           // Сохраняем настройки
  DEBUG_PRINT("OK!", "Init LoRa | Config:%s", LoRa.PrintParameters().c_str());
  delay(100);
}


/************************************************************/
enum PACKET_TYPE {
  MAIN_DATA = 0,     // Основной пакет (навигационные данные и положение сервоприводов)
  COMMAND_DATA = 1,  // Пакет с аргументом и значением
  CB_DATA = 2,       // CallBack
};
uint8_t packet_type = MAIN_DATA;

/* Структуры для отправки основных данных */
#pragma pack(push, 1)
typedef struct TX_DATA_t {
  uint8_t dev_id_set;    /* ID Устройства в рамках комплекта */
  uint8_t dev_id_h;      /* ID Устройства старший байт (соответствует байту адреса) */
  uint8_t dev_id_l;      /* ID Устройства младший байт (соответствует байту адреса) */
  uint8_t dev_channel;   /* Частотный канал Устройства */
  int32_t latitude;      /* Широта (миллионные доли градуса) */
  int32_t longitude;     /* Долгота (миллионные доли градуса) */
  int32_t altitude;      /* Высота (миллиметр) */
  int32_t speed;         /* Скорость */
  int32_t course;        /* Курс (тысячные доли градуса по часовой стрелке от севера) */
  uint8_t satellites;    /* Количество видимых спутников (штук) */
  uint8_t hdop;          /* Точность позиционирования (десятые доли, 11 соответствует 1.1) */
  bool valve;            /* Состояние клапана */
  int16_t servo_angle_1; /* Текущий угол серво машинки */
  uint8_t crc;           /* Контрольная сумма всех данных без поля CRC8 */
};

typedef struct TX_HEADER_FIX_t {
  uint8_t target_id_h;     // Целевой старший байт БАЗЫ
  uint8_t target_id_l;     // Целевой младший байт БАЗЫ
  uint8_t target_channel;  // Целевой частотный канал БАЗЫ
  uint8_t type;            // Тип пакета
  uint8_t size;            // Размер пакета
};

typedef struct TX_PACKET_FIX {
  TX_HEADER_FIX_t header;
  TX_DATA_t data;
};

typedef struct TX_HEADER_t {
  uint8_t type;  // Тип пакета
  uint8_t size;  // Размер пакета
};

typedef struct TX_PACKET {
  TX_HEADER_t header;
  TX_DATA_t data;
};
#pragma pack(pop)


/************************************************************/
/* Задача отправки навигационных данных */
void Task_LoRaTransmitter() {
  static uint8_t target_pack = packet_type;
  uint8_t target_id_h_t = 0;
  uint8_t target_id_l_t = 0;
  uint8_t target_channel_t = 0;

  if (LoRa.GetTxMode() == OPT_FMENABLE) {
    target_id_h_t = db[keys::BaseLoRa_H].toInt();
    target_id_l_t = db[keys::BaseLoRa_L].toInt();
    target_channel_t = db[keys::BaseLoRa_Ch].toInt();
  }
  /* Отправляем навигационные данные */
  switch (target_pack) {
    case MAIN_DATA:
      if (LoRa.GetTxMode() == OPT_FMENABLE) {
        /* Формируем и отправляем основной пакет типа FIXED */
        TX_PACKET_FIX packet;
        packet.header.target_id_h = target_id_h_t;
        packet.header.target_id_l = target_id_l_t;
        packet.header.target_channel = target_channel_t;
        packet.header.type = packet_type;
        packet.header.size = sizeof(TX_PACKET_FIX);
        packet.data.dev_id_set = db[keys::DevID_Set];
        packet.data.dev_id_h = LoRa.GetAddressH();
        packet.data.dev_id_l = LoRa.GetAddressL();
        packet.data.dev_channel = LoRa.GetChannel();
        packet.data.latitude = gnss.latitude;
        packet.data.longitude = gnss.longitude;
        packet.data.altitude = gnss.altitude;
        packet.data.speed = gnss.speed;
        packet.data.course = gnss.course;
        packet.data.satellites = gnss.satellites;
        packet.data.hdop = gnss.hdop;
        packet.data.valve = valve;
        packet.data.servo_angle_1 = servo_angle_1;
        packet.data.crc = get_crc_8((const char*)&packet.data, sizeof(TX_DATA_t) - sizeof(packet.data.crc));
        /* Отправляем пакет */
        if (LoRa.SendStruct(&packet, sizeof(TX_PACKET_FIX))) {
          char buffer[256];
          snprintf(buffer, sizeof(buffer), "Fixed || Type: %d, Size: %d | %s > %02X%02X-%d | LAT: %.3f, LNG: %.3f, ALT: %.2f | SPD: %.1f, CRS: %.1f | SAT: %d, HDOP: %.1f | V1: %d, S1: %d || CRC: %02X",
                   packet.header.type, packet.header.size,
                   get_id_data(packet.data.dev_id_set, packet.data.dev_id_h, packet.data.dev_id_l, packet.data.dev_channel),
                   packet.header.target_id_h, packet.header.target_id_l, packet.header.target_channel,
                   packet.data.latitude / 1000000.0f, packet.data.longitude / 1000000.0f, packet.data.altitude / 1000.0f,
                   packet.data.speed / 1000.0f, packet.data.course / 1000.0f,
                   packet.data.satellites, packet.data.hdop / 10.0f,
                   packet.data.valve, packet.data.servo_angle_1,
                   packet.data.crc);
          DEBUG_PRINT("Sent", "%s", buffer);
        } else {
          DEBUG_PRINT("ER!", "Sended Fixed Main Data");
        }
      } else {
        /* Формируем и отправляем основной пакет типа Transparent */
        TX_PACKET packet;
        packet.header.type = packet_type;
        packet.header.size = sizeof(TX_PACKET);
        packet.data.dev_id_set = db[keys::DevID_Set];
        packet.data.dev_id_h = LoRa.GetAddressH();
        packet.data.dev_id_l = LoRa.GetAddressL();
        packet.data.dev_channel = LoRa.GetChannel();
        packet.data.latitude = gnss.latitude;
        packet.data.longitude = gnss.longitude;
        packet.data.altitude = gnss.altitude;
        packet.data.speed = gnss.speed;
        packet.data.course = gnss.course;
        packet.data.satellites = gnss.satellites;
        packet.data.hdop = gnss.hdop;
        packet.data.valve = valve;
        packet.data.servo_angle_1 = servo_angle_1;
        packet.data.crc = get_crc_8(((const char*)&packet.data), (sizeof(TX_DATA_t) - sizeof(packet.data.crc)));
        /* Отправляем пакет */
        if (LoRa.SendStruct(&packet, sizeof(TX_PACKET))) {
          char buffer[256];
          snprintf(buffer, sizeof(buffer), "Transparent || Type: %d, Size: %d | ID: %d, < %02X%02X-%d > | LAT: %.2f, LNG: %.2f, ALT: %.1f | SPD: %.1f, CRS: %.1f | SAT: %d, HDOP: %.1f | V1: %d, S1: %d || CRC: %02X",
                   packet.header.type, packet.header.size,
                   packet.data.dev_id_set, packet.data.dev_id_h, packet.data.dev_id_l, packet.data.dev_channel,
                   packet.data.latitude / 1000000.0f, packet.data.longitude / 1000000.0f, packet.data.altitude / 1000.0f,
                   packet.data.speed / 1000.0f, packet.data.course / 1000.0f,
                   packet.data.satellites, packet.data.hdop / 10.0f,
                   packet.data.valve, packet.data.servo_angle_1,
                   packet.data.crc);
          DEBUG_PRINT("Sent", "%s", buffer);
        } else {
          DEBUG_PRINT("ER!", "Sended Transparent Main Data");
        }
      }
      break;
    case COMMAND_DATA:
      DEBUG_PRINT("OK!", "Sended Command Data");
      break;
    case CB_DATA:
      DEBUG_PRINT("OK!", "Sended CallBack");
      break;
    default:
      break;
  }

  packet_type = MAIN_DATA;
}


/************************************************************/
/* Перечисление поддерживаемых команд */
enum CMD_TYPE {
  RESTART = 0,     /* Перезагрузка */
  VALVE_STATE = 1, /* Управление клапаном */
  SRV_ANGLE = 2,   /* Установка угла сервопривода */
};


/************************************************************/
/* Задача получения и обработки пакета */
void Task_LoRaReceiver(void) {
  if (LoRa_Serial.available()) {
    /* Данные доступны, инициализируем переменные и обрабатываем пакет */
    uint8_t packet_type = 0;
    uint8_t packet_size = 0;
    uint8_t payload_size = 0;
    uint8_t payload_crc = 0;
    uint8_t calculated_crc = 0;

    /* Если не включен режим Fixed - игнорируем пакет */
    if (LoRa.GetTxMode() != OPT_FMENABLE) {
      DEBUG_PRINT("ER!", "Unable to Send Data, Change the Transmission Mode");
      goto final;
    }

    /* Базовая структура для работы с данными */
#pragma pack(push, 1)
    typedef struct RX_DATA_t {
      uint8_t data[55];  // Данные
      uint8_t crc;       // Контрольная сумма всех данных без поля CRC
    };

    typedef struct RX_HEADER_t {
      uint8_t type;  // Тип пакета
      uint8_t size;  // Размер пакета
    };

    typedef struct RX_PACKET {
      RX_HEADER_t header;  // Заголовок
      RX_DATA_t payload;   // Данные
    };
#pragma pack(pop)

    /* Обрабатываем данные */
    RX_PACKET packet;
    /* Читаем и проверяем тип пакета и размер */
    if (LoRa.GetStruct(&packet.header, sizeof(RX_HEADER_t)) != 0) {
      packet_type = packet.header.type;
      packet_size = packet.header.size;
      if (packet_type > sizeof(PACKET_TYPE) || packet_size > 58) {
        DEBUG_PRINT("ER!", "Data Pack Type or Size");
        goto final;
      }
      payload_size = packet_size - sizeof(RX_HEADER_t) - sizeof(packet.payload.crc) - 3;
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
    if (LoRa.GetStruct(&packet.payload.crc, sizeof(packet.payload.crc)) != 0) {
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
    if (packet_type == COMMAND_DATA) {
      /* Получили пакет с аргументом и значением */
#pragma pack(push, 1)
      struct CMD_DATA {
        uint8_t id;       // ID
        uint8_t command;  // Команда
        int16_t value;    // Значение
        bool cb_flag;     // Флаг CallBack (1 - пакет с подтверждением)
      };
#pragma pack(pop)
      CMD_DATA cmd;
      memcpy(&cmd, &packet.payload.data, payload_size);

      if (cmd.id != db[keys::DevID_Set].toInt()) { goto final; }

      switch (cmd.command) {
        case RESTART:
          if (cmd.value == 1) restart();
          break;
        case VALVE_STATE:
          cmd.value == 0 ? valve = false : valve = true;
          DEBUG_PRINT("Valve", "%d", valve);
          Task_LoRaTransmitter();
          break;
        case SRV_ANGLE:
          if (cmd.value < -360) {
            servo_angle_1 = db[keys::DevServo_1_min].toInt();
          } else if (cmd.value > 360) {
            servo_angle_1 = db[keys::DevServo_1_max].toInt();
          } else {
            servo_angle_1 = cmd.value;
          }
          Task_LoRaTransmitter();
          break;
        default:
          break;
      }

      DEBUG_PRINT("Received Data", "Command: %d, Val: %d, Callback: %d", cmd.command, cmd.value, cmd.cb_flag);
    }
final:
    LoRa.flush();
  }
}


/************************************************************/
/* Преобразуем значение в значение из перечисления */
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

OPTION getFixMode(const bool& value) {
  if (value == 0) {
    return OPT_FMDISABLE;
  } else {
    return OPT_FMENABLE;
  }
}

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
  // Читаем параметры из модуля, если не совпадают с настройками - записываем настройки
  LoRa.SetAddressH(db[keys::DevLoRa_H].toInt());                     // Установка старшего байта адреса устройства
  LoRa.SetAddressL(db[keys::DevLoRa_L].toInt());                     // Установка младшего байта адреса устройства
  LoRa.SetChannel(db[keys::DevLoRa_Ch].toInt());                     // Установка частотного канала устройства
  LoRa.SetParityBit(PB_8N1);                                         // Установка параметров бита четности
  LoRa.SetUARTBaudRate(UDR_9600);                                    // Установка скорости передачи по UART
  LoRa.SetAirDataRate(getSpeed(db[keys::DevAirDataRate]));           // Установка скорости передачи по радио каналу
  LoRa.SetTxMode(getFixMode(db[keys::DevFixMode]));                  // Установка режима передачи
  LoRa.SetPullupMode(OPT_IOPUSHPULL);                                // Настройка пинов как IO с подтяжкой
  LoRa.SetWORTiming(OPT_WAKEUP250);                                  // Wake Up на 250ms
  LoRa.SetFECMode(OPT_FECENABLE);                                    // Установка режима коррекции ошибок
  LoRa.SetTransmitPower(getPower(db[keys::DevTxPower]));             // Установка мощности передатчика
  LoRa.SaveParameters(PERMANENT);                                    // Сохраняем настройки
  DEBUG_PRINT("LoRa Config", "%s", LoRa.PrintParameters().c_str());  // Выводим настройки модуля
}
