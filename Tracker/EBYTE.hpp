#pragma once


#include <Stream.h>


#define PIN_RECOVER 50

// Режимы
enum MODE {
  MODE_NORMAL = 0,     // может отправлять и получать
  MODE_WAKEUP = 1,     // отправляет преамбулу для пробуждения приемника
  MODE_POWERDOWN = 2,  // не может передавать, прием работает только в режиме пробуждения
  MODE_PROGRAM = 3     // для программирования
};

// Варианты сохранения изменений навсегда или до выключения питания
enum HEAD {
  PERMANENT = 0xC0,
  TEMPORARY = 0xC2
};

// Варианты SPED битов
enum SPED {
  PB_8N1 = 0b00,       // Параметры порта - 8 бит / без контроля / 1 стоп бит (default)
  PB_8O1 = 0b01,       // Параметры порта - 8 бит / с контролем нечетности / 1 стоп бит
  PB_8E1 = 0b11,       // Параметры порта - 8 бит / с контролем четности / 1 стоп бит
  UDR_1200 = 0b000,    // Скорость порта - 1.2 kb/s
  UDR_2400 = 0b001,    // Скорость порта - 2.4 kb/s
  UDR_4800 = 0b010,    // Скорость порта - 4.8 kb/s
  UDR_9600 = 0b011,    // Скорость порта - 9.6 kb/s (default)
  UDR_19200 = 0b100,   // Скорость порта - 19.2 kb/s
  UDR_38400 = 0b101,   // Скорость порта - 34.8 kb/s
  UDR_57600 = 0b110,   // Скорость порта - 57.6 kb/s
  UDR_115200 = 0b111,  // Скорость порта - 115.2 kb/s
  ADR_300 = 0b000,     // Скорость передачи по радиоканалу - 0.3 kb/s
  ADR_1200 = 0b001,    // Скорость передачи по радиоканалу - 1.2 kb/s
  ADR_2400 = 0b010,    // Скорость передачи по радиоканалу - 2.4 kb/s (default)
  ADR_4800 = 0b011,    // Скорость передачи по радиоканалу - 4.8 kb/s
  ADR_9600 = 0b100,    // Скорость передачи по радиоканалу - 9.6 kb/s
  ADR_19200 = 0b101,   // Скорость передачи по радиоканалу - 19.2 kb/s
};

// Варианты опциональных битов
enum OPTION {
  OPT_FMDISABLE = 0b0,     // Режим передачи Fix Mode - выключен (default)
  OPT_FMENABLE = 0b1,      // Режим передачи Fix Mode - включен
  OPT_IOOPENDRAIN = 0b0,   // Режим работы IO - открытый сток
  OPT_IOPUSHPULL = 0b1,    // Режим работы IO - подтяжка (default)
  OPT_WAKEUP250 = 0b000,   // Время пробуждения - 250 ms (default)
  OPT_WAKEUP500 = 0b001,   // Время пробуждения - 500 ms
  OPT_WAKEUP750 = 0b010,   // Время пробуждения - 750 ms
  OPT_WAKEUP1000 = 0b011,  // Время пробуждения - 1 s
  OPT_WAKEUP1250 = 0b100,  // Время пробуждения - 1.25 s
  OPT_WAKEUP1500 = 0b101,  // Время пробуждения - 1.5 s
  OPT_WAKEUP1750 = 0b110,  // Время пробуждения - 1.75 s
  OPT_WAKEUP2000 = 0b111,  // Время пробуждения - 2 s
  OPT_FECDISABLE = 0b0,    // Контроль ошибок - выключен
  OPT_FECENABLE = 0b1,     // Контроль ошибок - включен (default)
  OPT_TP33 = 0b00,         // Мощность передатчика - 33 dBm (default)
  OPT_TP30 = 0b01,         // Мощность передатчика - 30 dBm
  OPT_TP27 = 0b10,         // Мощность передатчика - 27 dBm
  OPT_TP24 = 0b11          // Мощность передатчика - 24 dBm
};


class Stream;
class EBYTE {
public:
  /* Конструктор класса, получаем рабочий порт и пины M0, M1, AUX */
  EBYTE(Stream *s, uint8_t PIN_M0 = 1, uint8_t PIN_M1 = 2, uint8_t PIN_AUX = 5, uint8_t ATTEMPTS = 5)
    : _s(s), _M0(PIN_M0), _M1(PIN_M1), _AUX(PIN_AUX), _Attempts(ATTEMPTS) {}

  bool init() {
    pinMode(_AUX, INPUT);
    pinMode(_M0, OUTPUT);
    pinMode(_M1, OUTPUT);
    delay(10);

    /* Установка диапазона попыток */
    _Attempts = constrain(_Attempts, 1, 10);
    SetMode(MODE_NORMAL);

    /* Инициализация параметров */
    memset(_Params, 0, sizeof(_Params));
    SetMode(MODE_PROGRAM);
    _s->write(0xC3);
    _s->write(0xC3);
    _s->write(0xC3);

    /* Чтение заводских данных */
    _s->readBytes((uint8_t *)&_Params, sizeof(_Params));
    _Save = _Params[0];
    _Model = _Params[1];
    _Version = _Params[2];
    _Features = _Params[3];

    /* Проверка успешности чтения */
    bool found = (_Params[0] == 0xC3);
    int attempts = 0;

    while (!found && attempts < _Attempts) {
      memset(_Params, 0, sizeof(_Params));
      _s->write(0xC3);
      _s->write(0xC3);
      _s->write(0xC3);
      _s->readBytes((uint8_t *)&_Params, sizeof(_Params));
      found = (_Params[0] == 0xC3);
      attempts++;
      delay(100);
    }

    if (!found) {
      SetMode(MODE_NORMAL);
      return false;
    }

    /* Чтение настроек */
    memset(_Params, 0, sizeof(_Params));
    SetMode(MODE_PROGRAM);
    _s->write(0xC1);
    _s->write(0xC1);
    _s->write(0xC1);

    size_t bytesRead = _s->readBytes((uint8_t *)&_Params, sizeof(_Params));
    if (bytesRead != sizeof(_Params)) {
      SetMode(MODE_NORMAL);
      return false;
    }

    /* Обновление значений */
    _Save = _Params[0];
    _AddressHigh = _Params[1];
    _AddressLow = _Params[2];
    _Sped = _Params[3];
    _Channel = _Params[4];
    _Options = _Params[5];

    /* Извлечение дополнительных опций */
    _ParityBit = (_Sped & 0xC0) >> 6;
    _UARTDataRate = (_Sped & 0x38) >> 3;
    _AirDataRate = _Sped & 0x07;
    _OptionTrans = (_Options & 0x80) >> 7;
    _OptionPullup = (_Options & 0x40) >> 6;
    _OptionWakeup = (_Options & 0x38) >> 3;
    _OptionFEC = (_Options & 0x07) >> 2;
    _OptionPower = (_Options & 0x03);

    SetMode(MODE_NORMAL);
    return (_Params[0] == 0xC0);
  };


  bool available() {
    return _s->available();
  };

  /* Очистка */
  void flush() {
    _s->flush();
  };

  /************************************************************/
  /* Отправка / получение данных (структуры) */
  bool SendStruct(const void *TheStructure, uint16_t size_) {
    _buf = _s->write((uint8_t *)TheStructure, size_);
    CompleteTask(1000);
    return (_buf == size_);
  };
  uint8_t GetStruct(const void *TheStructure, uint16_t size_) {
    _buf = _s->readBytes((uint8_t *)TheStructure, size_);
    CompleteTask(1000);
    return _buf;
  };

  /************************************************************/
  /* Установка режима (программный, нормальный и т. д.) */
  void SetMode(uint8_t mode = MODE_NORMAL) {
    delay(PIN_RECOVER);
    switch (mode) {
      case MODE_NORMAL:
        digitalWrite(_M0, LOW);
        digitalWrite(_M1, LOW);
        break;
      case MODE_WAKEUP:
        digitalWrite(_M0, HIGH);
        digitalWrite(_M1, LOW);
        break;
      case MODE_POWERDOWN:
        digitalWrite(_M0, LOW);
        digitalWrite(_M1, HIGH);
        break;
      case MODE_PROGRAM:
        digitalWrite(_M0, HIGH);
        digitalWrite(_M1, HIGH);
        break;
      default:
        digitalWrite(_M0, LOW);
        digitalWrite(_M1, LOW);
        break;
    };
    delay(PIN_RECOVER);
    unsigned long amt = millis();
    while (_s->available()) {
      _s->read();
      if ((millis() - amt) > 5000) {
        Serial.println("runaway");
        break;
      }
    }
    CompleteTask(4000);
  };

  /* Очистка буфера (для перезапуска EBYTE после программирования) */
  void Reset() {
    SetMode(MODE_PROGRAM);
    _s->write(0xC4);
    _s->write(0xC4);
    _s->write(0xC4);
    CompleteTask(4000);
    SetMode(MODE_NORMAL);
  };

  /************************************************************/
  /* Установка / получение параметров SPED */
  void SetSped(uint8_t val) {
    _Sped = val;
  };
  uint8_t GetSped() {
    return _Sped;
  };

  /* Установка / получение параметров Options */
  void SetOptions(uint8_t val) {
    _Options = val;
  };
  uint8_t GetOptions() {
    return _Options;
  };

  /************************************************************/
  /* Установка / получение старшего байта, младшего адреса и канала */
  void SetAddressH(uint8_t val = 0) {
    _AddressHigh = val;
  };
  uint8_t GetAddressH() {
    return _AddressHigh;
  };
  void SetAddressL(uint8_t val = 0) {
    _AddressLow = val;
  };
  uint8_t GetAddressL() {
    return _AddressLow;
  };
  void SetChannel(uint8_t val) {
    _Channel = val;
  };
  uint8_t GetChannel() {
    return _Channel;
  };

  /* Установка / получение скорости передачи данных по воздуху */
  void SetAirDataRate(uint8_t val) {
    _AirDataRate = val;
    BuildSpedByte();
  };
  uint8_t GetAirDataRate() {
    return _AirDataRate;
  };

  /* Установка / получение параметров бита четности */
  void SetParityBit(uint8_t val) {
    _ParityBit = val;
    BuildSpedByte();
  };
  uint8_t GetParityBit() {
    return _ParityBit;
  };

  /* Установка / получение опциональных битов */
  void SetTxMode(uint8_t val) {
    _OptionTrans = val;
    BuildOptionByte();
  };
  uint8_t GetTxMode() {
    return _OptionTrans;
  };

  /* Установка / получение настроек пинов */
  void SetPullupMode(uint8_t val) {
    _OptionPullup = val;
    BuildOptionByte();
  };
  uint8_t GetPullupMode() {
    return _OptionPullup;
  };

  /* Установка / получение настроек времени пробуждения */
  void SetWORTiming(uint8_t val) {
    _OptionWakeup = val;
    BuildOptionByte();
  };
  uint8_t GetWORTiming() {
    return _OptionWakeup;
  };

  /* Установка / получение настроек коррекции ошибок */
  void SetFECMode(uint8_t val) {
    _OptionFEC = val;
    BuildOptionByte();
  };
  uint8_t GetFECMode() {
    return _OptionFEC;
  };

  /* Установка / получение выходной мощность передатчика */
  void SetTransmitPower(uint8_t val) {
    _OptionPower = val;
    BuildOptionByte();
  };
  uint8_t GetTransmitPower() {
    return _OptionPower;
  };

  /* Установка / получение скорости передачи данных UART */
  void SetUARTBaudRate(uint8_t val) {
    _UARTDataRate = val;
    BuildSpedByte();
  };
  uint8_t GetUARTBaudRate() {
    return _UARTDataRate;
  };

  /* Получение состояния пина AUX */
  bool GetAux() {
    return digitalRead(_AUX);
  };


  /* Вспомогательная функция формирования HEX значения из числа */
  String formatHex(byte value) {
    String hexValue = String(value, HEX);
    if (hexValue.length() < 2) { hexValue = "0" + hexValue; }
    hexValue.toUpperCase();
    return hexValue;
  }

  /* Метод вывода настроек */
  String PrintParameters(void) {
    /* Извлечение настроек */
    _ParityBit = (_Sped & 0XC0) >> 6;
    _UARTDataRate = (_Sped & 0X38) >> 3;
    _AirDataRate = _Sped & 0X07;
    _OptionTrans = (_Options & 0X80) >> 7;
    _OptionPullup = (_Options & 0X40) >> 6;
    _OptionWakeup = (_Options & 0X38) >> 3;
    _OptionFEC = (_Options & 0X07);
    _OptionPower = (_Options & 0X03);

    /* Формирование строки вывода */
    String lora_param = "\r\n  Model: " + String(_Model) + " | Version: " + String(_Version) + " | Features: " + String(_Features) + " | Mode: " + String(_Save) + "\r\n";
    lora_param += "  RF Param. (HL-Ch): " + formatHex(_AddressHigh) + formatHex(_AddressLow) + "-" + String(_Channel) + "\r\n";
    /* Дополнения до 8 бит */
    auto formatBinary = [](byte value) {
      String binValue = String(value, BIN);
      while (binValue.length() < 8) {
        binValue = "0" + binValue;
      }
      return binValue;
    };
    lora_param += "  SPED: " + formatBinary(_Sped) + " | Options: " + formatBinary(_Options);
    return lora_param;
  };

  /* Сохранение параметров */
  void SaveParameters(uint8_t val = PERMANENT) {
    SetMode(MODE_PROGRAM);
    _s->write(val);
    _s->write(_AddressHigh);
    _s->write(_AddressLow);
    _s->write(_Sped);
    _s->write(_Channel);
    _s->write(_Options);
    delay(PIN_RECOVER);
    CompleteTask(4000);
    SetMode(MODE_NORMAL);
  };


protected:
  /* Ожидание, пока модуль не прекратит передачу */
  void CompleteTask(unsigned long timeout = 0) {
    unsigned long t = millis();
    if (((unsigned long)(t + timeout)) == 0) { t = 0; }
    if (_AUX != -1) {
      while (digitalRead(_AUX) == LOW) {
        delay(PIN_RECOVER);
        if ((millis() - t) > timeout) {
          break;
        }
      }
    } else {
      delay(1000);
    }
  };

  /* Метод построения байта SPED для программирования (набор из нескольких переменных) */
  void BuildSpedByte() {
    _Sped = 0;
    _Sped = ((_ParityBit & 0xFF) << 6) | ((_UARTDataRate & 0xFF) << 3) | (_AirDataRate & 0xFF);
  };

  /* Метод построения байта Options для программирования (набор из нескольких переменных) */
  void BuildOptionByte() {
    _Options = 0;
    _Options = ((_OptionTrans & 0xFF) << 7) | ((_OptionPullup & 0xFF) << 6) | ((_OptionWakeup & 0xFF) << 3) | ((_OptionFEC & 0xFF) << 2) | (_OptionPower & 0b11);
  };

private:
  /* Последовательный порт */
  Stream *_s;

  /* Пины */
  int8_t _M0;
  int8_t _M1;
  int8_t _AUX;

  /* Буфер для получения и отправки 6 байт из/в модуль */
  uint8_t _Params[6];

  /* Отдельные переменные для каждого из 6 байтов */
  uint8_t _Save;
  uint8_t _AddressHigh;
  uint8_t _AddressLow;
  uint8_t _Sped;
  uint8_t _Channel;
  uint8_t _Options;
  uint8_t _Attempts;

  /* Переменные для Опций */
  uint8_t _ParityBit;
  uint8_t _UARTDataRate;
  uint8_t _AirDataRate;
  uint8_t _OptionTrans;
  uint8_t _OptionPullup;
  uint8_t _OptionWakeup;
  uint8_t _OptionFEC;
  uint8_t _OptionPower;
  uint8_t _Model;
  uint8_t _Version;
  uint8_t _Features;
  uint8_t _buf;
};
