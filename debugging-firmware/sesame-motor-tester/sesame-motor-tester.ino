#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

// ======================================================================
// --- CONFIGURATION ---
// ======================================================================

// Instantiate the PCA9685 driver object (Default I2C address is 0x40)
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

// Define I2C Pins for your board (Using S2 Mini as reference from your previous file)
#define I2C_SDA 21
#define I2C_SCL 22

// Servo pulse counts for PCA9685 at 50Hz frequency
// You may need to tune these slightly if your servos over-rotate or buzz at limits
const int SERVOMIN = 150; // Approx 500us (0 degrees)
const int SERVOMAX = 600; // Approx 2500us (180 degrees)

// Tracking whether a motor is active (since PCA9685 doesn't have an .attached() state)
bool motorActive[8] = {false, false, false, false, false, false, false, false};

// Prototypes
void moveMotor(int id, int angle);
void moveAll(int angle);
void stopMotors();

// ======================================================================
// --- SETUP ---
// ======================================================================

void setup() {
  Serial.begin(115200);
  while (!Serial);

  Serial.println("-----------------------------------");
  Serial.println("   Sesame Motor Tester (PCA9685)   ");
  Serial.println("-----------------------------------");
  Serial.println("Commands:");
  Serial.println("1. id,angle   -> e.g. '0,90'");
  Serial.println("2. all,angle  -> e.g. 'all,90'");
  Serial.println("3. stop       -> Cuts signal / Powers down motors");
  Serial.println("-----------------------------------");
  Serial.println("Status: Motors are currently OFF (Limp).");

  // Initialize custom I2C pins
  Wire.begin(I2C_SDA, I2C_SCL);

  // Initialize PCA9685
  pwm.begin();
  pwm.setOscillatorFrequency(27000000); // Standard PCA9685 clock frequency
  pwm.setPWMFreq(50);                   // Servos operate at 50Hz

  // Explicitly cut signals to all 8 channels on boot to keep them loose
  stopMotors();
}

// ======================================================================
// --- MAIN LOOP ---
// ======================================================================

void loop() {
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim(); // Remove whitespace/newlines

    if (input.length() == 0) return;

    // --- Check for STOP command ---
    if (input.equalsIgnoreCase("stop")) {
      stopMotors();
      return;
    }

    // --- Parse "key,value" format ---
    int commaIndex = input.indexOf(',');
    
    if (commaIndex != -1) {
      String cmd = input.substring(0, commaIndex);
      String valStr = input.substring(commaIndex + 1);
      int angle = valStr.toInt();

      // Check Angle Limits
      if (angle < 0) angle = 0;
      if (angle > 180) angle = 180;

      // Check if command is "all" or a motor ID
      if (cmd.equalsIgnoreCase("all")) {
        moveAll(angle);
      } else {
        int motorId = cmd.toInt();
        // Basic check to ensure "0" wasn't actually text garbage
        if (motorId == 0 && cmd.charAt(0) != '0') {
           Serial.println("Error: Invalid Motor ID");
        } else {
           moveMotor(motorId, angle);
        }
      }
      
    } else {
      Serial.println("Error: Invalid format. Use 'id,angle', 'all,angle', or 'stop'.");
    }
  }
}

// ======================================================================
// --- HELPER FUNCTIONS ---
// ======================================================================

void moveMotor(int id, int angle) {
  if (id < 0 || id > 7) {
    Serial.println("Error: Motor ID must be 0-7");
    return;
  }

  // Convert the 0-180 degree angle to PCA9685 pulse counts
  int pulse = map(angle, 0, 180, SERVOMIN, SERVOMAX);

  // Write pulse directly to specified PCA9685 channel
  // Parameters: channel, on-time (always 0), off-time (pulse width)
  pwm.setPWM(id, 0, pulse);
  
  motorActive[id] = true;
  
  Serial.print("OK: Motor ");
  Serial.print(id);
  Serial.print(" -> ");
  Serial.println(angle);
}

void moveAll(int angle) {
  Serial.print("Moving ALL to ");
  Serial.println(angle);
  for (int i = 0; i < 8; i++) {
    moveMotor(i, angle);
  }
}

void stopMotors() {
  Serial.println("Stopping (Cutting signal) all motors...");
  for (int i = 0; i < 8; i++) {
    // Setting both ON and OFF times to 0 turns off the channel completely, 
    // stopping the pulse sequence and causing the servo to go limp.
    pwm.setPWM(i, 0, 0);
    motorActive[i] = false;
  }
  Serial.println("Motors are now OFF.");
}