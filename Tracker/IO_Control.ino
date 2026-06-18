


#define VALVE_PIN 7
#define SERVO_1 8 /* Рекомендуемые пины для ESP32-S3: 1-21, 35-45, 47-48, Standart - 500..2400us (MG995 - 1000..2000us) */

int minUs = 500;
int maxUs = 2400;
Servo Servo_1;


/************************************************************/
/* Инициализация внешней периферии (IO клапана и сервопривод) */
void Init_IO(void) {
  /* Инициализация светодиода Status */
  pinMode(RGB_LED_PIN, OUTPUT);
  neopixelWrite(RGB_LED_PIN, RGB_BRIGHTNESS_MIN, RGB_BRIGHTNESS_MIN, RGB_BRIGHTNESS_MIN);

  /* Настраиваем пин для клапана */
  pinMode(VALVE_PIN, OUTPUT);
  digitalWrite(VALVE_PIN, HIGH);

  /* Настраиваем сервопривод */
  ESP32PWM::allocateTimer(0);
  Servo_1.attach(SERVO_1, minUs, maxUs);
  Servo_1.setPeriodHertz(50);

  DEBUG_PRINT("OK!", "Init IO");
  delay(100);
}


/************************************************************/
/* Задача работы с клапаном и сервоприводом */
void Task_IO_Control(void) {
  static bool old_valve_1 = 0;
  static int old_servo_angle_1 = 0;

  if (old_valve_1 != valve) {
    old_valve_1 = valve;
    digitalWrite(VALVE_PIN, valve ? LOW : HIGH);
  }

  if (old_servo_angle_1 != servo_angle_1) {
    old_servo_angle_1 = servo_angle_1;
    Servo_1.write(servo_angle_1);
  }
}
