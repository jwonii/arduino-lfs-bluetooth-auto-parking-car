#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>

#define TRIG_LEFT 13
#define ECHO_LEFT 8
#define TRIG_RIGHT 12
#define ECHO_RIGHT 11

#define LT_MODULE_L A2 
#define LT_MODULE_F A1 
#define LT_MODULE_R A0 
#define ENA 10         
#define EN1 7          
#define EN2 3          
#define ENB 9          
#define EN3 4          
#define EN4 2  

#define LIGHT_SENSOR_PIN A3 // 조도 센서 핀
#define LIGHT_THRESHOLD 380 // 조도 센서 임계값

#define BT_TXD 6
#define BT_RXD 5
#define LED_PIN 1 // LED 핀

LiquidCrystal_I2C lcd(0x27, 16, 2);
SoftwareSerial btSerial(BT_TXD, BT_RXD);

String carMode = "LFS"; // 차량 모드 (초기값: LFS)
String previousCarMode = "LFS"; // 이전 모드를 저장

unsigned long Time0, Time1;
unsigned long TimeGap = 0;

int obstacleData[8] = {0}; // 장애물 탐지 데이터 저장
int currentPosition = 0; // 현재 위치
int isReturning = 0; // Detection 복귀 여부
bool canIncrementPosition = true; // Position 업데이트 가능 여부
bool isParking = false;
bool forMillis = false;

int targetParkingPosition = -1;
int targetParkingJunction = -1;
int targetParkingDirection;

int UTurn_Mode = 0; // 0: Left Trun, 1: Right Turn

int TH_BLACK_F = 200;//200;
int TH_BLACK_L = 200;//200;
int TH_BLACK_R = 150;//200;

int rot_speed = 200;
int speed = 140;

int obs_dist = 40;
int obs_delay = 420;

enum State { STATE_FORWARD, STATE_TURN_LEFT, STATE_TURN_RIGHT, STATE_U_TURN, STATE_PARK, STATE_STOP, STATE_TURN};
State currentState = STATE_FORWARD;

void init_LT_modules() {
  pinMode(LT_MODULE_L, INPUT);
  pinMode(LT_MODULE_F, INPUT);
  pinMode(LT_MODULE_R, INPUT);
}

void initUltrasonicSensors() {
  pinMode(TRIG_LEFT, OUTPUT);
  pinMode(ECHO_LEFT, INPUT);
  pinMode(TRIG_RIGHT, OUTPUT);
  pinMode(ECHO_RIGHT, INPUT);
}

bool lt_isleft() {
  int ret = analogRead(LT_MODULE_L);
  return (ret > TH_BLACK_L); 
}

bool lt_isforward() {
  int ret = analogRead(LT_MODULE_F);
  return (ret > TH_BLACK_F); 
}

bool lt_isright() {
  int ret = analogRead(LT_MODULE_R);
  return (ret > TH_BLACK_R); 
}

bool ls_isdark() {
  int ret = analogRead(LIGHT_SENSOR_PIN);
  return (ret < LIGHT_THRESHOLD);
}

// 초음파 센서 거리 측정
int measureDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH);
  int distance = duration * 0.034 / 2; // 거리 계산 (cm)
  return distance;
}

void findParkingPosition() {
  for (int i = 0; i < 8; i++) {
    if (obstacleData[i] == 0) { // 장애물이 없는 위치
      targetParkingPosition = i + 1; // 이미지 기준 8~1
      targetParkingJunction = (targetParkingPosition - 1) % 4 + 1;
      targetParkingDirection = (targetParkingPosition > 4) ? 1 : 0;
      break;
    }
  }
}

// 장애물 감지 및 저장
void detectObstacle() {
  int distanceLeft = measureDistance(TRIG_LEFT, ECHO_LEFT);
  int distanceRight = measureDistance(TRIG_RIGHT, ECHO_RIGHT);

  if (currentPosition == 1) {
    obstacleData[4] = (distanceRight > 0 && distanceRight < obs_dist) ? 1 : 0; // 5번
    obstacleData[0] = (distanceLeft > 0 && distanceLeft < obs_dist) ? 1 : 0;  // 1번
    
  } else if (currentPosition == 2) {
    obstacleData[5] = (distanceRight > 0 && distanceRight < obs_dist) ? 1 : 0; // 6번
    obstacleData[1] = (distanceLeft > 0 && distanceLeft < obs_dist) ? 1 : 0;  // 2번
  } else if (currentPosition == 3) {
    obstacleData[6] = (distanceRight > 0 && distanceRight < obs_dist) ? 1 : 0; // 7번
    obstacleData[2] = (distanceLeft > 0 && distanceLeft < obs_dist) ? 1 : 0;  // 3번
  } else if (currentPosition == 4) {
    obstacleData[7] = (distanceRight > 0 && distanceRight < obs_dist) ? 1 : 0; // 8번
    obstacleData[3] = (distanceLeft > 0 && distanceLeft < obs_dist) ? 1 : 0;  // 4번
  }
  // Serial.println("Left: " + String(distanceLeft) + "Right: " + String(distanceRight));
}

// 블루투스 명령 처리
void handleBluetooth() {
  // if (btSerial.available())   Serial.println(btSerial.available());

  if (btSerial.available()) {
    char command = btSerial.read();
    // Serial.println(command);
    if (command == '0') {
      carMode = "LFS"; // LFS 모드로 전환
      digitalWrite(LED_PIN, LOW);
      currentState = STATE_FORWARD;
    } else if (command == '1') {
      carMode = "STOP"; // 차량 정지 모드
      digitalWrite(EN1, LOW);
      digitalWrite(EN2, LOW);
      analogWrite(ENA, 0);
      digitalWrite(EN3, LOW);
      digitalWrite(EN4, LOW);
      analogWrite(ENB, 0);
      digitalWrite(LED_PIN, HIGH); // LED 점등

    } else if (command == '2') {
      carMode = "Detection"; // Detection 모드로 전환
      digitalWrite(LED_PIN, LOW); // LED 소등
      currentPosition = 0;
      currentState = STATE_FORWARD;
    }
  }
}

// LCD 업데이트
void updateLCD() {
  if (carMode != previousCarMode) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Mode: ");
    lcd.print(carMode);
    previousCarMode = carMode; // 이전 모드 업데이트
    if (carMode == "Parking") {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Loc: ");
      for (int i = 0; i < 8; i++) {
        if (obstacleData[i] == 1) {
          lcd.setCursor(12-i, 0);
          lcd.print(8-i);
        }
      }
    }
  }
}

// LFS 상태 업데이트
void updateStateLFS() {
  bool left = lt_isleft();
  bool forward = lt_isforward();
  bool right = lt_isright();
  bool dark = ls_isdark();
  
  if (!dark) {
    switch (currentState) {
      case STATE_FORWARD:
        if (left)                             currentState = STATE_TURN_LEFT;
        else if (!left && !forward && right)  currentState = STATE_TURN_RIGHT;
        else if (!left && !forward && !right) currentState = STATE_U_TURN;
        //   if (impTime == 0) {
        //     impTime = currentTime;
        //     currentState = STATE_TURN_LEFT;
        //   } else if (currentTime - impTime >= timeDelay) {
        //     currentState = STATE_U_TURN;
        //   }
        // } else {
        //   impTime = 0;
        break;
      case STATE_TURN_LEFT:
        UTurn_Mode = 0;
        if (forward && !left) currentState = STATE_FORWARD; 
        break;
      case STATE_TURN_RIGHT:
        UTurn_Mode = 1;
        if (forward && !right) currentState = STATE_FORWARD;
        break;
      case STATE_U_TURN:
        if (forward)             currentState = STATE_FORWARD; 
        else if (left && !right) currentState = STATE_TURN_LEFT;
        else if (!left && right) currentState = STATE_TURN_RIGHT;
        break;
      case STATE_STOP:
        currentState = STATE_FORWARD;
    }
  } else currentState = STATE_STOP;
}

// Detection 상태 업데이트
void updateStateDetection() {
  bool left = lt_isleft();
  bool forward = lt_isforward();
  bool right = lt_isright();

  if (currentState == STATE_FORWARD) {
    if ((forward && left) || (forward && right)) {
      if (isReturning == 0) {
        currentPosition++;
        delay(obs_delay);
        detectObstacle();
        // Serial.println("Current Position: " + String(currentPosition));

      }
    }
    switch (currentPosition) {
      case 0:
        Time0 = millis();
        break;
      case 1:
        isReturning = 0;
        break;
      case 4:
        if (isReturning == 0) isReturning = 1;
    }
    if (isReturning == 2) {
      // Serial.print("Time: " + String(millis() - Time0));
      // Serial.println("    Threshold: " + String(TimeGap * 2 + 3000));
      if ((millis() - Time0) > (TimeGap * 2 + 4000)) {
        findParkingPosition();
        currentPosition = 0;
        UTurn_Mode = 0;
        currentState = STATE_STOP;
        carMode = "Parking";
      }
    }
  }

  switch (currentState) {
    case STATE_FORWARD:
      if (left && !right)      currentState = STATE_TURN_LEFT;
      else if (!left && right) currentState = STATE_TURN_RIGHT;
      else if (!left && !forward && !right) {
        if (isReturning == 1) {
          delay(1000);
          TimeGap = millis() - Time0;
          isReturning = 2;
          // Serial.println("Time Gap: " + String(TimeGap));
        }
        currentState = STATE_U_TURN;
      }
      break;
    case STATE_TURN_LEFT:
    case STATE_TURN_RIGHT:
      if (forward) currentState = STATE_FORWARD;
      break;
    case STATE_U_TURN:
      if (forward)             currentState = STATE_FORWARD; 
      else if (left && !right) currentState = STATE_TURN_LEFT;
      else if (!left && right) currentState = STATE_TURN_RIGHT;
      break;
  }
}

void updateStateParking() {
  bool left = lt_isleft();
  bool forward = lt_isforward();
  bool right = lt_isright();
  
  if (currentState == STATE_FORWARD) {
    if ((forward && left && canIncrementPosition) || (forward && right && canIncrementPosition)) {
      currentPosition++;
      canIncrementPosition = false;
    }
    if (!left && !right && !canIncrementPosition) {
      canIncrementPosition = true;
    }
  }
  // if (currentPosition == (targetParkingPosition - 1) % 4 + 1) {
  //   isParking = true;
  //   delay(obs_delay / 2);
  //   if (targetParkingPosition < 4) {
  //     currentState = STATE_TURN_LEFT; 
  //   } else {
  //     currentState = STATE_TURN_RIGHT;
  //   }
  // }

  switch (currentState) {
    case STATE_FORWARD:
      if (left) {
        if (currentPosition == targetParkingJunction && targetParkingDirection == 0) {
          UTurn_Mode = 0;
          currentState = STATE_TURN_LEFT;
          Time1 = millis();
          forMillis = true;
        } 
      }  
      else if (!left && right) {
        if (currentPosition == targetParkingJunction && targetParkingDirection == 1) {
          UTurn_Mode = 1;
          currentState = STATE_TURN_RIGHT;
          Time1 = millis();
          forMillis = true;
        }
      }
      else if (!left && !forward && !right) {
        if (forMillis && millis() - Time1 > 3500) currentState = STATE_PARK;
        else currentState = STATE_U_TURN;
      }
      break;
    case STATE_TURN_LEFT:
      if (forward && !left) currentState = STATE_FORWARD;
      break;
    case STATE_TURN_RIGHT:
      if (forward && !right) currentState = STATE_FORWARD;
      break;
    case STATE_U_TURN:
      if (forward)             currentState = STATE_FORWARD; 
      else if (left && !right) currentState = STATE_TURN_LEFT;
      else if (!left && right) currentState = STATE_TURN_RIGHT;
      break;
    case STATE_STOP:
      delay(5000);
      currentState = STATE_TURN;
      delay(obs_delay * 2);
      break;
    case STATE_TURN:
      if (right) {
        delay(obs_delay);
        currentState = STATE_U_TURN;
      }  
  }
}

// 상태 실행
void executeState() {
  if (carMode == "LFS") {
    rot_speed = 220; //210;
    speed = 170;
  } else if (carMode == "Detection") {
    rot_speed = 190; //160;
    speed = 160; //120;
  } else if (carMode == "Parking") {
    rot_speed = 180;
    speed = 120;
  }
  switch (currentState) {
    case STATE_FORWARD:
      // impTime = 0;
      //Serial.println("going forward");
      digitalWrite(EN1, HIGH);
      digitalWrite(EN2, LOW);
      analogWrite(ENA, speed);
      digitalWrite(EN3, HIGH);
      digitalWrite(EN4, LOW);
      analogWrite(ENB, speed);
      break;

    case STATE_TURN_LEFT:
      //Serial.println("turning left");
      digitalWrite(EN1, LOW);
      digitalWrite(EN2, HIGH);
      analogWrite(ENA, rot_speed);
      digitalWrite(EN3, HIGH);
      digitalWrite(EN4, LOW);
      analogWrite(ENB, rot_speed);
      break;

    case STATE_TURN_RIGHT:
      //Serial.println("turning right");
      digitalWrite(EN1, HIGH);
      digitalWrite(EN2, LOW);
      analogWrite(ENA, rot_speed);
      digitalWrite(EN3, LOW);
      digitalWrite(EN4, HIGH);
      analogWrite(ENB, rot_speed);
      break;

    case STATE_TURN:
    case STATE_U_TURN:
      //Serial.println("U-turn");
      if (UTurn_Mode == 0) {
        digitalWrite(EN1, LOW);
        digitalWrite(EN2, HIGH);
        analogWrite(ENA, rot_speed);
        digitalWrite(EN3, HIGH);
        digitalWrite(EN4, LOW);
        analogWrite(ENB, rot_speed);
      } else if (UTurn_Mode == 1) {
        digitalWrite(EN1, HIGH);
        digitalWrite(EN2, LOW);
        analogWrite(ENA, rot_speed);
        digitalWrite(EN3, LOW);
        digitalWrite(EN4, HIGH);
        analogWrite(ENB, rot_speed);
      }  
      break;
    
    case STATE_STOP:
    case STATE_PARK:
      //Serial.println("Parking...");
      digitalWrite(EN1, LOW);
      digitalWrite(EN2, LOW);
      analogWrite(ENA, 0);
      digitalWrite(EN3, LOW);
      digitalWrite(EN4, LOW);
      analogWrite(ENB, 0);
      break;
  }
}

void setup() {
  init_LT_modules();
  initUltrasonicSensors();
  pinMode(LIGHT_SENSOR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT); // LED 핀 설정
  pinMode(TRIG_LEFT, OUTPUT);
  pinMode(TRIG_RIGHT, OUTPUT);
  pinMode(ECHO_LEFT, INPUT);
  pinMode(ECHO_RIGHT, INPUT);

  // Serial.begin(9600);
  btSerial.begin(9600);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Mode: " + carMode); // 초기 모드 LFS 표시
}

void loop() {
  // currentTime = millis();

  // 블루투스 명령 처리
  handleBluetooth();

  // LCD 업데이트
  updateLCD();

  // 상태 업데이트 및 실행
  if (carMode == "LFS")            updateStateLFS();
  else if (carMode == "Detection") updateStateDetection();
  else if (carMode == "Parking")   updateStateParking();
  else if (carMode == "STOP")      currentState = STATE_STOP;
  
  executeState();
  

  // Serial.println(currentPosition);
  // for (int ii = 0; ii < 8; ii++) {
  //   Serial.print(obstacleData[ii]);
  // }
  // Serial.println("");

  // Serial.print(currentState);
  // Serial.print(" " + String(analogRead(LT_MODULE_L)));
  // Serial.print(" " + String(analogRead(LT_MODULE_F)));
  // Serial.print(" " + String(analogRead(LT_MODULE_R)));
  // Serial.print(" " + String(lt_isleft()));
  // Serial.print(" " + String(lt_isforward()));
  // Serial.println(" " + String(lt_isright()));
  //Serial.println(analogRead(LIGHT_SENSOR_PIN));


}
