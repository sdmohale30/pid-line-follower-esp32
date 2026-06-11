#include <BluetoothSerial.h>

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled! Please run `make menuconfig` to and enable it
#endif

BluetoothSerial SerialBT;

// ================= MOTOR PINS =================
#define AIN1 18
#define AIN2 19
#define PWMA 23

#define BIN1 5
#define BIN2 17
#define PWMB 22

#define STBY 21

// ================= SENSOR =================
const int numSensors = 8;
int sensorPins[numSensors] = {34, 35, 32, 33, 25, 26, 27, 14};
int sensorValue[8];

// ================= PID SETTINGS =================
float Kp = 25;
float Ki = 0;
float Kd = 15;

int lastError = 0;
int integral = 0;

// ================= SPEED =================
int baseSpeed = 150;
int maxSpeed = 255;

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  // --- START BLUETOOTH ---
  SerialBT.begin("LFR_Tuning"); 
  Serial.println("Bluetooth Started! Ready to pair.");

  pinMode(AIN1, OUTPUT); pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT); pinMode(BIN2, OUTPUT);
  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, HIGH);

  ledcSetup(0, 1000, 8);
  ledcSetup(1, 1000, 8);
  ledcAttachPin(PWMA, 0);
  ledcAttachPin(PWMB, 1);

  Serial.println("PID Line Follower Started");
}

// ================= READ POSITION =================
int readLine() {
  long weightedSum = 0;
  long total = 0;

  for(int i = 0; i < numSensors; i++) {
    sensorValue[i] = analogRead(sensorPins[i]);
    int value = sensorValue[i];

    // Commenting out the continuous serial print so it doesn't flood Bluetooth/USB
    // Serial.print(value);
    // Serial.print("\t");

    weightedSum += (long)value * (i * 1000);
    total += value;
  }

  // Serial.println();

  if(total == 0) return 3500; // lost line

  return weightedSum / total; // position (0 to 7000)
}

// ================= LOOP =================
void loop() {
  // --- BLUETOOTH LISTENING LOGIC ---
  if (SerialBT.available()) {
    char command = SerialBT.read(); 
    
    if (command == 'P' || command == 'p') {
      Kp = SerialBT.parseFloat(); 
      SerialBT.print("Kp updated to: "); SerialBT.println(Kp);
    } 
    else if (command == 'I' || command == 'i') {
      Ki = SerialBT.parseFloat();
      SerialBT.print("Ki updated to: "); SerialBT.println(Ki);
    }
    else if (command == 'D' || command == 'd') {
      Kd = SerialBT.parseFloat();
      SerialBT.print("Kd updated to: "); SerialBT.println(Kd);
    }
    
    // Reset integral when tuning to prevent mathematical explosions
    integral = 0; 
  }

  int position = readLine();
  int error = position - 3500;  // center = 3500

  integral += error;
  int derivative = error - lastError;

  int correction = (Kp * error) + (Ki * integral) + (Kd * derivative);

  lastError = error;

  int leftSpeed = baseSpeed + correction;
  int rightSpeed = baseSpeed - correction;

  // constrain speed
  leftSpeed = constrain(leftSpeed, 0, maxSpeed);
  rightSpeed = constrain(rightSpeed, 0, maxSpeed);

  // move motors
  moveMotor(leftSpeed, rightSpeed);

  // Optional: Send data to Bluetooth terminal to see what the bot sees
  // SerialBT.print("Pos: "); SerialBT.print(position);
  // SerialBT.print(" | Error: "); SerialBT.println(error);
}

// ================= MOTOR CONTROL =================
void moveMotor(int left, int right) {
  // LEFT MOTOR
  if(left >= 0) {
    digitalWrite(AIN1, HIGH);
    digitalWrite(AIN2, LOW);
  } else {
    digitalWrite(AIN1, LOW);
    digitalWrite(AIN2, HIGH);
    left = -left;
  }

  // RIGHT MOTOR
  if(right >= 0) {
    digitalWrite(BIN1, HIGH);
    digitalWrite(BIN2, LOW);
  } else {
    digitalWrite(BIN1, LOW);
    digitalWrite(BIN2, HIGH);
    right = -right;
  }

  ledcWrite(0, left);
  ledcWrite(1, right);
}
