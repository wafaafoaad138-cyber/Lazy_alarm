// Lazy Alarm - Arduino Nano, DS1307, I2C LCD 16x2, 4x4 keypad, buzzer
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include <RTClib.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
RTC_DS1307 rtc;

char keys[4][4] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowPins[4] = {9, 8, 7, 6};
byte colPins[4] = {5, 4, 3, 2};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, 4, 4);

const int buzzerPin = 10;
int alarmHour = 7, alarmMinute = 30;
bool ringing = false, setting = false;
int answer = 0, lastMinute = -1;
String input = "";

void show(String top, String bottom) {
  lcd.clear();
  lcd.print(top);
  lcd.setCursor(0, 1);
  lcd.print(bottom);
}

String two(int n) {
  return (n < 10 ? "0" : "") + String(n);
}

void newQuestion() {
  int a = random(10, 50), b = random(10, 50);
  answer = a + b;
  input = "";
  show(String(a) + " + " + String(b) + " = ?", "");
}

void setup() {
  pinMode(buzzerPin, OUTPUT);
  lcd.init();
  lcd.backlight();
  if (!rtc.begin()) {
    show("RTC Error!", "");
    while (true);
  }
  if (!rtc.isrunning()) rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  randomSeed(analogRead(A0));
}

void loop() {
  DateTime now = rtc.now();
  char key = keypad.getKey();

  if (ringing) {
    digitalWrite(buzzerPin, (millis() / 200) % 2);
    if (key >= '0' && key <= '9' && input.length() < 3) input += key;
    if (key == '*') input = "";
    if (key) {
      lcd.setCursor(0, 1);
      lcd.print(input + "                ");
    }
    if (key == '#' && input.length() > 0) {
      if (input.toInt() == answer) {
        ringing = false;
        digitalWrite(buzzerPin, LOW);
        show("Good Morning", "ya Batal!");
        delay(3000);
        lcd.clear();
      } else {
        newQuestion();
      }
    }
    return;
  }

  if (now.hour() == alarmHour && now.minute() == alarmMinute && lastMinute != now.minute()) {
    lastMinute = now.minute();
    ringing = true;
    setting = false;
    newQuestion();
    return;
  }
  if (now.minute() != alarmMinute) lastMinute = -1;

  if (key == 'A') {
    setting = true;
    input = "";
    show("Set alarm HHMM", "");
  } else if (setting) {
    if (key >= '0' && key <= '9') {
      input += key;
      lcd.print(key);
    }
    if (input.length() == 4) {
      int h = input.substring(0, 2).toInt();
      int m = input.substring(2).toInt();
      if (h < 24 && m < 60) {
        alarmHour = h;
        alarmMinute = m;
        show("Alarm saved!", "");
      } else {
        show("Invalid time!", "");
      }
      delay(1500);
      lcd.clear();
      setting = false;
    }
  } else {
    lcd.setCursor(0, 0);
    lcd.print("Time  " + two(now.hour()) + ":" + two(now.minute()) + ":" + two(now.second()));
    lcd.setCursor(0, 1);
    lcd.print("Alarm " + two(alarmHour) + ":" + two(alarmMinute));
  }
}
