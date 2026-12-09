# Lazy_alarm/*
 * Project: Smart Math-Challenge Alarm Clock
 * Description: An embedded alarm system built with Arduino Nano that supports 
 *              multiple alarms and requires solving a randomly generated math 
 *              problem (+, -, *) to stop the alarm.
 * Hardware: Arduino Nano, 16x2 I2C LCD, DS1307 RTC Module, 4x4 Matrix Keypad, Active Buzzer
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include <RTClib.h>

// Initialize the LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Initialize the Real-Time Clock module (DS1307)
RTC_DS1307 rtc; 

// 4x4 Matrix Keypad configuration
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowPins[ROWS] = {9, 8, 7, 6}; // Row pin connections
byte colPins[COLS] = {5, 4, 3, 2}; // Column pin connections
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

const int buzzerPin = 10; // Buzzer output pin

// Multiple Alarms variables (3 independent alarms)
const int NUM_ALARMS = 3;
int alarmHours[NUM_ALARMS]   = {7, 8, 14};     // Default alarm hours
int alarmMinutes[NUM_ALARMS] = {30, 0, 0};     // Default alarm minutes
bool alarmActive[NUM_ALARMS] = {true, false, false};
int currentAlarm = 0; // Currently selected alarm index (0, 1, or 2)

bool isRinging = false;
int num1, num2, correctAnswer;
char mathOperator;
String userInput = "";

void setup() {
  pinMode(buzzerPin, OUTPUT);
  lcd.init();
  lcd.backlight();
  
  if (!rtc.begin()) {
    lcd.print("RTC Error!");
    while (1);
  }

  // To sync the RTC time with your device for the first time only:
  // Uncomment the line below, upload the code, then comment it again and re-upload:
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__))); 

  randomSeed(analogRead(A0)); // Seed the random number generator using floating analog pin noise
  lcd.print("Smart Alarm Ready");
  delay(1500);
  lcd.clear();
}

void loop() {
  DateTime now = rtc.now();
  char key = keypad.getKey();

  // Handle active alarm ringing state
  if (isRinging) {
    handleRinging(key);
    return;
  }

  // Display current time and selected alarm status on the LCD
  lcd.setCursor(0, 0);
  lcd.print("Time: ");
  printTwoDigits(now.hour());
  lcd.print(":");
  printTwoDigits(now.minute());
  lcd.print(":");
  printTwoDigits(now.second());

  lcd.setCursor(0, 1);
  lcd.print("Alm");
  lcd.print(currentAlarm + 1);
  lcd.print(": ");
  printTwoDigits(alarmHours[currentAlarm]);
  lcd.print(":");
  printTwoDigits(alarmMinutes[currentAlarm]);
  lcd.print(alarmActive[currentAlarm] ? " ON " : " OFF");

  // Press 'A' to set a new time for the selected alarm
  if (key == 'A') {
    setAlarmTime(currentAlarm);
  }
  // Press 'B' to toggle the selected alarm ON or OFF
  else if (key == 'B') {
    alarmActive[currentAlarm] = !alarmActive[currentAlarm];
  }
  // Press 'C' to switch between Alarm 1, Alarm 2, and Alarm 3
  else if (key == 'C') {
    currentAlarm = (currentAlarm + 1) % NUM_ALARMS;
  }

  // Trigger the alarm when the current time matches any active alarm
  for (int i = 0; i < NUM_ALARMS; i++) {
    if (alarmActive[i] && now.hour() == alarmHours[i] && now.minute() == alarmMinutes[i] && now.second() == 0) {
      startAlarm();
      break;
    }
  }
}

void startAlarm() {
  isRinging = true;
  userInput = "";
  
  // Generate a random math problem (+, -, or *)
  int op = random(0, 3);
  if (op == 0) {
    mathOperator = '+';
    num1 = random(10, 50);
    num2 = random(10, 50);
    correctAnswer = num1 + num2;
  } else if (op == 1) {
    mathOperator = '-';
    num1 = random(20, 60);
    num2 = random(5, num1); // Ensures non-negative answer
    correctAnswer = num1 - num2;
  } else {
    mathOperator = '*';
    num1 = random(2, 12);
    num2 = random(2, 12);
    correctAnswer = num1 * num2;
  }
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Solve: ");
  lcd.print(num1);
  lcd.print(" ");
  lcd.print(mathOperator);
  lcd.print(" ");
  lcd.print(num2);
  lcd.setCursor(0, 1);
  lcd.print("Ans: ");
}

void handleRinging(char key) {
  // Pulse the active buzzer on and off every 300ms using non-blocking timing
  if ((millis() / 300) % 2 == 0) {
    digitalWrite(buzzerPin, HIGH);
  } else {
    digitalWrite(buzzerPin, LOW);
  }

  if (key) {
    if (key >= '0' && key <= '9') {
      userInput += key;
      lcd.setCursor(5, 1);
      lcd.print(userInput);
    } 
    else if (key == '*') { // Press '*' to clear the current input
      userInput = "";
      lcd.setCursor(5, 1);
      lcd.print("        ");
    } 
    else if (key == '#') { // Press '#' to submit the answer
      if (userInput.toInt() == correctAnswer) {
        digitalWrite(buzzerPin, LOW); // Turn off the buzzer completely
        isRinging = false;
        lcd.clear();
        lcd.print("Correct! Good Day");
        delay(2000);
        lcd.clear();
      } else {
        // Incorrect answer feedback
        userInput = "";
        lcd.setCursor(5, 1);
        lcd.print("Wrong!  ");
        delay(800);
        lcd.setCursor(5, 1);
        lcd.print("        ");
      }
    }
  }
}

void setAlarmTime(int index) {
  lcd.clear();
  lcd.print(" Set Alarm");
  lcd.print(index + 1);
  lcd.print(" ");
  lcd.setCursor(0, 1);
  String timeStr = "";
  
  while (timeStr.length() < 4) {
    char k = keypad.getKey();
    if (k >= '0' && k <= '9') {
      timeStr += k;
      lcd.print(k);
    }
  }
  
  int h = timeStr.substring(0, 2).toInt();
  int m = timeStr.substring(2, 4).toInt();
  
  if (h >= 0 && h < 24 && m >= 0 && m < 60) {
    alarmHours[index] = h;
    alarmMinutes[index] = m;
    alarmActive[index] = true;
    lcd.clear();
    lcd.print("Alarm Saved!");
  } else {
    lcd.clear();
    lcd.print("Invalid Time!");
  }
  delay(1500);
  lcd.clear();
}

void printTwoDigits(int number) {
  if (number < 10) lcd.print("0");
  lcd.print(number);
}