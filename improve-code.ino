#include<IRremote.hpp>
#include<LiquidCrystal.h>
#include<EEPROM.h>
#define trigPin 7
#define echoPin 2
#define RS_PIN 13
#define E_PIN 12
#define D4 11
#define D5 10
#define D6 9
#define D7 8
#define IR_RECEIVE_PIN 5
#define IR_PLAY_BUTTON 67
#define IR_UP_BUTTON 21
#define IR_EQ_BUTTON 9
#define IR_DOWN_BUTTON 7
#define IR_OFF_BUTTON 22
#define IR_1_BUTTON 12
#define BUTTON_PIN 3
#define LUMOSITY_PIN A1
#define LED_2_PIN 6
#define LED_1_PIN 4
#define LED_0_PIN A0
#define IR_SAFE_DELAY 80
LiquidCrystal lcd(RS_PIN , E_PIN , D4 , D5 , D6 , D7);
unsigned long delayStart = 500;
volatile unsigned long timeBegin = 0;
volatile unsigned long timeEnd = 0;
unsigned long lastTimeButtonChange = 0;
unsigned long delayButton = 60;
unsigned long lastTimeCalculate = 0;
unsigned long lastTimeLed1Change = 0;
unsigned long lastTimeLed0Change_screen1 = 0;
unsigned long lastTimeLed0Change = 0;
unsigned long delayLed1 = 300;
double previous_distance = 400;
volatile bool end = false;
volatile bool press = false;
bool reset_screen = 0;
bool completed_reset_screen = 0;
byte distance_screen = 0;
enum ScreenState {
    DistanceScreen,
    LockScreen,
    LumosityScreen,
    ResetScreen,
    OffScreen
};
ScreenState currentScreen = DistanceScreen;
void echoPinState(){
  if (digitalRead(echoPin) == HIGH){
     timeBegin = micros();
  }
  else {
    timeEnd = micros();
    end = true;
  }
}
void trigPinStart(){
    digitalWrite(trigPin , LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin , HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin , LOW);
}
void buttonPress(){
  press = true;
}
double getDistance(){
  double duration = timeEnd - timeBegin;
  double distance = duration / (58.0);
  if (distance > 400){
    distance = previous_distance;
  }
  else{
    distance = (previous_distance) * 0.7 + distance * 0.3;
    previous_distance = distance;
  }
  return distance;
}
void calculate_distance(){
  unsigned long timeNow = millis();
  if (timeNow - lastTimeCalculate > delayStart){
      trigPinStart();    
      lastTimeCalculate = timeNow;
  }
}
void blinkLed(int LED_PIN , unsigned long &lastTimeLed1Change , unsigned long delayLed1){
  unsigned long now = millis();
  if (now - lastTimeLed1Change > delayLed1){
      digitalWrite(LED_PIN , !digitalRead(LED_PIN));
      lastTimeLed1Change = now;
  }
}
void unlock_screen(ScreenState twobefore_screen){
  lcd.clear();
  currentScreen = twobefore_screen;
}
void blinkLed0_and_print(){
  if (currentScreen == DistanceScreen){
      if (end){
      double x = getDistance();
      double time = map(x , 0 , 400 , 0 , 1600);
      blinkLed(LED_0_PIN , lastTimeLed0Change , time);
      lcd.setCursor(0 , 0);
      lcd.print("Dist: ");
      lcd.setCursor(6 , 0);
      if (distance_screen == 0){ lcd.print(x) , lcd.print(" cm ");}
      else { lcd.print(x /2.54); lcd.print("inch ");}

      lcd.setCursor(0 , 1);
      if (x < 10){
        lcd.clear();
        currentScreen = LockScreen;
      }
      else if (x >= 10 and x <= 50){
        lcd.print("!! Warning");
      }
      else{
        lcd.print("No obstacle");
      }
      end = false;
    }
  }
  else if (currentScreen == LockScreen){
    blinkLed(LED_0_PIN , lastTimeLed0Change_screen1 , delayLed1);
  }
  else{
    if (end){
      double x = getDistance();
      double time = map(x , 0 , 400 , 0 , 1600);
      blinkLed(LED_0_PIN , lastTimeLed0Change , time);
      end = false;
    }
  }
}
void screen1_lock(){
  lcd.print("!!! Obstacle !!!");
  lcd.setCursor(0 , 1);
  lcd.print("Press to unlock"); 
  currentScreen = LockScreen;
}
void screen2_lumosity(){
  lcd.setCursor(0 , 0);
  lcd.print("Lumosity:  ");
  int x = analogRead(LUMOSITY_PIN);
  lcd.print(x); 
  currentScreen = LumosityScreen;
}
void blinkLed2(){
  int x = analogRead(LUMOSITY_PIN);
  int value = map(x , 0 , 1023 , 0 , 255);
  analogWrite(LED_2_PIN , value);
}
void initializing(){
  distance_screen = EEPROM.read(1);
  if (distance_screen > 1){
    distance_screen = 0;
    EEPROM.write(1 , distance_screen);
  }
  byte x = EEPROM.read(0);
  byte q = EEPROM.read(2);
  // Serial.print(x);
  // Serial.print(" ");
  // Serial.print(q);
  lcd.setCursor(0 , 0);
  if (q != x){
      lcd.setCursor(0 , 0);
      for (int i = 0 ; i < 16 ; i++){
        lcd.print(char(255));
        delay(100);
      }
      lcd.clear();
      EEPROM.update(0 , q);
  }
  lcd.print("Initializing...");
  delay(3000);
  lcd.clear();
  EEPROM.update(2 , q + 1);
}
void setup(){
  lcd.begin(16 , 2);
  Serial.begin(115200);
  pinMode(trigPin , OUTPUT);
  pinMode(echoPin , INPUT);
  pinMode(BUTTON_PIN , INPUT);
  pinMode(LUMOSITY_PIN , INPUT);
  pinMode(LED_2_PIN , OUTPUT);
  pinMode(LED_1_PIN , OUTPUT);
  pinMode(LED_0_PIN , OUTPUT);
  IrReceiver.begin(IR_RECEIVE_PIN);
  attachInterrupt(digitalPinToInterrupt(echoPin) , echoPinState , CHANGE);
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN) , buttonPress , RISING);
  initializing();
}
void loop(){
    // distance caculate
  unsigned long timeNow = millis();
  if (timeNow - lastTimeButtonChange > delayButton){
    if (press){
      unlock_screen(DistanceScreen);
      lastTimeButtonChange = timeNow;
      press = false;
    }
  }
  if (IrReceiver.decode()){
      if (IrReceiver.decodedIRData.protocol == UNKNOWN){
        IrReceiver.resume();
        return;
      }
      if (IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT){
        IrReceiver.resume();
        return;
      }
      int command = IrReceiver.decodedIRData.command;
      Serial.println(command);
      switch (command){
        case IR_PLAY_BUTTON:{
          unlock_screen(DistanceScreen);  
          break;
        }
        case IR_EQ_BUTTON:{
          distance_screen = abs(distance_screen - 1);
          EEPROM.update(1 , distance_screen);
          break;
        }
        case IR_UP_BUTTON:{
          reset_screen = 0;
          completed_reset_screen = 0;
          if (currentScreen <= 1){
            unlock_screen(currentScreen + 1);
          }
          else{
            unlock_screen(DistanceScreen);
          }
          break;
        }
        case IR_DOWN_BUTTON:{
          reset_screen = 0;
          completed_reset_screen = 0;
          if (currentScreen >= 1){
            unlock_screen(currentScreen - 1);
          }
          else{
            unlock_screen(LumosityScreen);
          }
          break;
        }
        case IR_OFF_BUTTON:{
            currentScreen = OffScreen;
            distance_screen = 0;
            break;
        }
        case IR_1_BUTTON:{
            currentScreen = ResetScreen;
            break;
        }
        default:{
          Serial.println("invalid data");
          break;
        }

      }
      IrReceiver.resume();
  }
    if (IrReceiver.isIdle()){
      blinkLed2();
      // Serial.print("Screen: ");
      // Serial.println(currentScreen);
      switch (currentScreen){
          case DistanceScreen:{
              calculate_distance();
              blinkLed0_and_print();
              break;
          }
          case LockScreen:{
              screen1_lock();
              blinkLed(LED_1_PIN , lastTimeLed1Change , delayLed1);
              blinkLed0_and_print();
              break;
          }
          case LumosityScreen:{
              screen2_lumosity();  
              break;
          }
          case ResetScreen:{
              lcd.setCursor(0 , 0);
              lcd.print("Press on OFF to ");
              lcd.setCursor(0 , 1);
              lcd.print("reset settings");
              break;
          }
          case OffScreen:{
              lcd.setCursor(0 , 0);
              lcd.print("Settings have   ");
              lcd.setCursor(0 , 1);
              lcd.print("been reset      ");
              delay(1500);
              currentScreen = DistanceScreen;
              break;
          }
      }
    }
}