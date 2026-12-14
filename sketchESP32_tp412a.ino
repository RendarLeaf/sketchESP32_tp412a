#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <LiquidCrystal_I2C.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>
#define printByte(args) write(args);

uint8_t degree[8] = {
	0b01100, 
	0b10010, 
	0b10010, 
	0b01100, 
	0b00000, 
	0b00000, 
	0b00000, 
	0b00000
} ;

constexpr char SERVICE_UUID[] = "4fafc201-1fb5-459e-8fcc-c5c9c331914b";
constexpr char GRAVITY_UUID[] = "11111111-1111-1111-1111-111111111111";
constexpr char SPEEDUP_UUID[] = "22222222-2222-2222-2222-222222222222";
constexpr char SPEEDDOWN_UUID[] = "33333333-3333-3333-3333-333333333333";
constexpr char SPEEDH_UUID[] = "44444444-4444-4444-4444-444444444444";
constexpr char STARTPOS_UUID[] = "55555555-5555-5555-5555-555555555555";
constexpr char FUEL_UUID[] = "66666666-6666-6666-6666-666666666666";
constexpr char CRASH_UUID[] = "77777777-7777-7777-7777-777777777777";
constexpr char STATE_UUID[] = "88888888-8888-8888-8888-888888888888";

BLECharacteristic *pGravity;
BLECharacteristic *pSpeedUp;
BLECharacteristic *pSpeedDown;
BLECharacteristic *pSpeedH;
BLECharacteristic *pStartPos;
BLECharacteristic *pFuel;
BLECharacteristic *pCrash;
BLECharacteristic *pState;

double posV{0};
double posH{0};
double startPos{50};
double posGoal{0};
double fuel{0};
double speedH{0};
double speedV{0};
double gravity{1};
double landingThreshhold{ -2 };

double maxSpeedUp{ 5 };
double maxSpeedDown{ -9 };
double maxSpeedH{ 9 };
byte gameStage{ 4 };


byte buzzer{ 13 };
byte button{ 34 };
byte up{ 25 };
byte down{ 27 };
byte left{ 14 };
byte right{ 26 };

LiquidCrystal_I2C lcd(0x3f, 16, 2);
const int MPU_ADDR = 0x68;


class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *server) override {
  }

  void onDisconnect(BLEServer *pServer) override {
    pServer->getAdvertising()->start();
  }
};

void setup() {
  BLEDevice::init("Bogdan32");
  BLEServer *server = BLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());
  BLEService *pService = server->createService(SERVICE_UUID);
  pGravity = pService->createCharacteristic(
    GRAVITY_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  pGravity->addDescriptor(new BLE2902());
  pGravity->setValue(0);
  pSpeedUp = pService->createCharacteristic(
    SPEEDUP_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  pSpeedUp->addDescriptor(new BLE2902());
  pSpeedUp->setValue(0);
  pSpeedDown = pService->createCharacteristic(
    SPEEDDOWN_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  pSpeedDown->setValue(0);
  pSpeedDown->addDescriptor(new BLE2902());
  pSpeedH = pService->createCharacteristic(
    SPEEDH_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  pSpeedH->addDescriptor(new BLE2902());
  pSpeedH->setValue(0);
  pStartPos = pService->createCharacteristic(
    STARTPOS_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  pStartPos->addDescriptor(new BLE2902());
  pStartPos->setValue(0);
  pFuel = pService->createCharacteristic(
    FUEL_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  pFuel->addDescriptor(new BLE2902());
  pFuel->setValue(0);
  pCrash = pService->createCharacteristic(
    CRASH_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  pCrash->addDescriptor(new BLE2902());
  pCrash->setValue(0);
  pState = pService->createCharacteristic(
    STATE_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  pState->addDescriptor(new BLE2902());
  pState->setValue(0);
  pService->start();
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->start();  // Essential line!


  pinMode(buzzer, OUTPUT);
  pinMode(up, OUTPUT);
  pinMode(down, OUTPUT);
  pinMode(left, OUTPUT);
  pinMode(right, OUTPUT);
  pinMode(button, INPUT);

  digitalWrite(up, HIGH);
  digitalWrite(down, HIGH);
  digitalWrite(left, HIGH);
  digitalWrite(right, HIGH);


  // put your setup code here, to run once:
  Serial.begin(115200);
  Wire.begin();

  // Wake up the MPU-6050 (it starts in sleep mode by default)
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);  // PWR_MGMT_1 register
  Wire.write(0x00);  // Set to 0 to wake up
  Wire.endTransmission(true);

  lcd.init();       // Initialize the LCD
  lcd.backlight();  // Turn on the backlight
  lcd.clear();
  lcd.createChar(0, degree);
  lcd.home();
}

void loop() {
  // put your main code here, to run repeatedly:
  if (gameStage == 0) {
    uint8_t *v = pState->getData();
    if (*v == 1) {
      posH = 0;
      v = pStartPos->getData();
      startPos = (double)*v;
      posV = startPos;
      posGoal = (int)random(-60, 61);
      v = pFuel->getData();
      fuel = (double)*v;
      speedH = 0;
      speedV = 0;
      v = pGravity->getData();
      gravity = (double)*v;
      v = pCrash->getData();
      landingThreshhold = (double)*v;

      v = pSpeedUp->getData();
      maxSpeedUp = (double)*v;
      v = pSpeedDown->getData();
      maxSpeedDown = (double)*v;
      v = pSpeedH->getData();
      maxSpeedH = (double)*v;
      gameStage = 1;
      lcd.setCursor(0, 0);
      lcd.print((int)posV);
      lcd.setCursor(2, 0);
      lcd.print(":");
      lcd.print((int)posH);
      lcd.setCursor(7, 0);
      lcd.print("d:");
      lcd.print((int)(posGoal - posH));
      lcd.setCursor(13, 0);
      lcd.print("f");
      lcd.print((int)fuel);
      lcd.setCursor(0, 1);
      lcd.print(speedV);
      lcd.setCursor(3, 1);
      lcd.print(":");
      lcd.print((int)speedH);
      lcd.setCursor(12, 1);
      lcd.print(" 0");
      lcd.printByte(0);
    } else {
      delay(100);
    }
  } else if (gameStage == 1) {
    // Point to the first accelerometer data register (ACCEL_XOUT_H)
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x3B);
    Wire.endTransmission(false);

    // Request 6 bytes (2 bytes each for X, Y, and Z axes)
    Wire.requestFrom(MPU_ADDR, 6, true);

    // Combine high and low bytes into 16-bit signed integers
    int16_t rawAccX = Wire.read() << 8 | Wire.read();
    int16_t rawAccY = Wire.read() << 8 | Wire.read();
    int16_t rawAccZ = Wire.read() << 8 | Wire.read();

    // Convert raw values to g's (default sensitivity is ±2g -> 16384 LSB/g)
    float accX = rawAccX / 16384.0;
    float accY = rawAccY / 16384.0;
    float accZ = rawAccZ / 16384.0;

    // Calculate Roll angle in degrees
    float roll = atan2(accY, accZ) * 180.0 / PI;
    speedV -= (gravity / 10);
    if (digitalRead(button) == 0) {
      if (fuel != 0) {
        speedV += (accZ * 0.5);
        speedH += (accY * 0.5);
        if (abs(speedH) > maxSpeedH) {
          speedH = (speedH / abs(speedH)) * maxSpeedH;
        }
      }
      fuel -= 0.1;
      if (fuel < 0) {
        fuel = 0;
      }
    }
    if (speedV > maxSpeedUp) {
      speedV = maxSpeedUp;
    } else if (speedV < maxSpeedDown) {
      speedV = maxSpeedDown;
    }


    posV += speedV/10;
    posH += speedH/10;
    bool warning = false;
    if (abs(posH) > 90) {
      tone(buzzer, (int)((100 - abs(posH)) * 100));
      if (posH > 0) {
        digitalWrite(right, LOW);
      } else {
        digitalWrite(left, LOW);
      }
      warning = true;
    } else {
      digitalWrite(right, HIGH);
      digitalWrite(left, HIGH);
    }

    if (posV < 30 && speedV < landingThreshhold) {
      tone(buzzer, 10000);
      digitalWrite(down, LOW);
      warning = true;
    } else if (posV > 90) {
      tone(buzzer, (int)((100 - posV) * 100));
      digitalWrite(up, LOW);
      warning = true;
    } else {
      digitalWrite(down, HIGH);
      digitalWrite(up, HIGH);
    }

    if (!warning) {
      noTone(buzzer);
    }

    if (posV > 100 || abs(posH) > 100) {
      gameStage = 3;
      digitalWrite(down, HIGH);
      digitalWrite(up, HIGH);
      digitalWrite(right, HIGH);
      digitalWrite(left, HIGH);
      noTone(buzzer);
    } else if (posV < 0 && speedV > landingThreshhold && abs(posH - posGoal) < 3) {
      gameStage = 2;
      digitalWrite(down, HIGH);
      digitalWrite(up, HIGH);
      digitalWrite(right, HIGH);
      digitalWrite(left, HIGH);
      noTone(buzzer);
    } else if (posV < 0) {
      gameStage = 3;
      digitalWrite(down, HIGH);
      digitalWrite(up, HIGH);
      digitalWrite(right, HIGH);
      digitalWrite(left, HIGH);
      noTone(buzzer);
    }


    lcd.setCursor(0, 0);
    lcd.print((int)posV);
    if ((int)posV < 10) {
      lcd.print(" ");
    }
    lcd.print(":");
    if ((int)posH >= 0) {
      lcd.print(" ");
    }
    lcd.print((int)posH);
    if (abs((int)posV) < 10) {
      lcd.print(" ");
    }
    lcd.setCursor(7, 0);
    lcd.print("d:");
    lcd.print((int)(posGoal - posH));
    if (abs((int)(posGoal - posH)) < 10) {
      lcd.print(" ");
    }
    if ((int)(posGoal - posH) < 0) {
      lcd.print(" ");
    }
    lcd.setCursor(13, 0);
    lcd.print("f");
    lcd.print((int)fuel);
    if ((int)fuel == 9) {
      lcd.print(" ");
    }
    lcd.setCursor(0, 1);
    lcd.print(speedV);
    lcd.setCursor(4, 1);
    if (speedV >= 0) {
      lcd.print(" ");
    }
    lcd.print(":");
    lcd.print(speedH);
    if (speedH >= 0) {
      lcd.print(" ");
    }
    lcd.setCursor(12, 1);
    lcd.print((int)roll);
    lcd.printByte(0);
    if ((int)roll >= 0) {
      lcd.print(" ");
    }
    if (abs(roll) < 10) {
      lcd.print(" ");
    }
    delay(100);
  } else if (gameStage == 2) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("victory");
    tone(buzzer, 2000);
    delay(1000);
    tone(buzzer, 4000);
    delay(1000);
    tone(buzzer, 8000);
    delay(1000);
    noTone(buzzer);
    gameStage = 4;
    pState->setValue(0);
  } else if (gameStage == 3) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("defeat");
    tone(buzzer, 8000);
    delay(1000);
    tone(buzzer, 4000);
    delay(1000);
    tone(buzzer, 2000);
    delay(1000);
    noTone(buzzer);
    gameStage = 4;
    pState->setValue(0);
  } else if (gameStage == 4) {
    posH = 0;
    startPos = 50;
    posV = startPos;
    posGoal = (int)random(-60, 61);
    fuel = 20;
    speedH = 0;
    speedV = 0;
    gravity = 1;
    landingThreshhold = -3;
    maxSpeedUp = 5;
    maxSpeedDown = -5;
    maxSpeedH = 4;
    gameStage = 1;
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print((int)posV);
    lcd.setCursor(2, 0);
    lcd.print(":");
    lcd.print((int)posH);
    lcd.setCursor(7, 0);
    lcd.print("d:");
    lcd.print((int)(posGoal - posH));
    lcd.setCursor(13, 0);
    lcd.print("f");
    lcd.print((int)fuel);
    lcd.setCursor(0, 1);
    lcd.print(speedV);
    lcd.setCursor(3, 1);
    lcd.print(":");
    lcd.print((int)speedH);
    lcd.setCursor(12, 1);
    lcd.print(" 0");
    lcd.printByte(0);
  }
}
