
const uint8_t PIN_ENA = 10;
const uint8_t PIN_IN1 = 9;
const uint8_t PIN_IN2 = 8;

const uint8_t PIN_ENB = 5;
const uint8_t PIN_IN3 = 7;
const uint8_t PIN_IN4 = 6;


const uint8_t PIN_TRIG = 3;
const uint8_t PIN_ECHO = 4;

const uint8_t SENSOR_COUNT = 8;
const uint8_t SENSOR_PINS[] = {A0, A1, A2, A3, A4, A5, A6, A7}; 



float Kp = 0.06; 
float Ki = 0.0005; 
float Kd = 1.2;    


const int MIN_PWM = 90; 
const int BASE_SPEED = 120; 
const int MAX_SPEED = 180;
const int TURN_SPEED = 110; 

const int SETPOINT = 3500;      

const unsigned long SONAR_INTERVAL = 50; 
const unsigned long LOG_INTERVAL = 250;   


int sensorMin[SENSOR_COUNT];
int sensorMax[SENSOR_COUNT];


float lastError = 0;
float integral = 0;
int lastKnownDirection = 0; 


unsigned long previousSonarMillis = 0;
int obstacleDistance = 200; 

// System Timers
unsigned long previousLogMillis = 0;



void calibrateSensors();
int readLineWeighted();
void computePID(int position);
void driveMotors(int leftSpeed, int rightSpeed);
void checkSonarSmart(); 
void handleRecovery();
int getSensorPattern();

void setup() {
  Serial.begin(115200);
  Serial.println("System Initializing...");

  // Motor Pins
  pinMode(PIN_ENA, OUTPUT); pinMode(PIN_ENB, OUTPUT);
  pinMode(PIN_IN1, OUTPUT); pinMode(PIN_IN2, OUTPUT);
  pinMode(PIN_IN3, OUTPUT); pinMode(PIN_IN4, OUTPUT);

  // Sonar Pins
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  // Initialize Min/Max arrays
  for(int i=0; i<SENSOR_COUNT; i++) {
    sensorMin[i] = 1023;
    sensorMax[i] = 0;
  }

  // Calibration Phase
  Serial.println("Calibrating... SWEEP ROBOT ACROSS LINE");
  digitalWrite(13, HIGH); 
  
  unsigned long calStart = millis();
  while(millis() - calStart < 4000) {
    calibrateSensors();
  }
  
  digitalWrite(13, LOW); 
  Serial.println("Calibration Complete.");
}


void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousSonarMillis >= SONAR_INTERVAL) {
    previousSonarMillis = currentMillis;
    checkSonarSmart();
  }

  if (obstacleDistance > 0 && obstacleDistance < 15) {
    driveMotors(0, 0); // Hard Brake
    // Blink LED to indicate I see an obstacle
    digitalWrite(13, HIGH); 
    return; // Stop the loop here
  } else {
    digitalWrite(13, LOW);
  }

  // --- Task 2: Line Sensing ---
  int position = readLineWeighted();
  int pattern = getSensorPattern();

 
  
 
  if (pattern == 0b11110000 || pattern == 0b11100000) { 
    driveMotors(-TURN_SPEED, TURN_SPEED); // Spin Left
    delay(50); 
    return;
  }
  else if (pattern == 0b00001111 || pattern == 0b00000111) {
    driveMotors(TURN_SPEED, -TURN_SPEED); // Spin Right
    delay(50);
    return;
  }

  if (position == -1) {
    handleRecovery();
  } else {
    computePID(position);
  }
}


void calibrateSensors() {
  for (int i = 0; i < SENSOR_COUNT; i++) {
    int val = analogRead(SENSOR_PINS[i]);
    if (val < sensorMin[i]) sensorMin[i] = val;
    if (val > sensorMax[i]) sensorMax[i] = val;
  }
}

int readLineWeighted() {
  long weightedSum = 0;
  long sum = 0;
  bool onLine = false;

  for (int i = 0; i < SENSOR_COUNT; i++) {
    int val = analogRead(SENSOR_PINS[i]);
    if (sensorMax[i] != sensorMin[i]) {
      val = map(val, sensorMin[i], sensorMax[i], 0, 1000);
    }
    val = constrain(val, 0, 1000);
    if (val > 200) onLine = true;
    weightedSum += (long)val * (i * 1000);
    sum += val;
  }
  if (!onLine) return -1;
  return weightedSum / sum;
}

int getSensorPattern() {
  int pattern = 0;
  for (int i = 0; i < SENSOR_COUNT; i++) {
    int val = analogRead(SENSOR_PINS[i]);
    int threshold = (sensorMin[i] + sensorMax[i]) / 2;
    if (val > threshold) {
      pattern |= (1 << (7 - i)); 
    }
  }
  return pattern;
}

void computePID(int position) {
  float error = position - SETPOINT;
  integral += error;
  integral = constrain(integral, -5000, 5000);
  float derivative = error - lastError;
  float output = (Kp * error) + (Ki * integral) + (Kd * derivative);
  lastError = error;
  
  if (error > 500) lastKnownDirection = 1; 
  if (error < -500) lastKnownDirection = -1; 

  int leftSpeed = BASE_SPEED + output;
  int rightSpeed = BASE_SPEED - output;
  driveMotors(leftSpeed, rightSpeed);
}

void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed = constrain(leftSpeed, -MAX_SPEED, MAX_SPEED);
  rightSpeed = constrain(rightSpeed, -MAX_SPEED, MAX_SPEED);

  if (leftSpeed > 0) {
    digitalWrite(PIN_IN1, HIGH); digitalWrite(PIN_IN2, LOW);
    analogWrite(PIN_ENA, leftSpeed);
  } else if (leftSpeed < 0) {
    digitalWrite(PIN_IN1, LOW); digitalWrite(PIN_IN2, HIGH);
    analogWrite(PIN_ENA, abs(leftSpeed));
  } else {
    digitalWrite(PIN_IN1, LOW); digitalWrite(PIN_IN2, LOW);
    analogWrite(PIN_ENA, 255); 
  }

  if (rightSpeed > 0) {
    digitalWrite(PIN_IN3, HIGH); digitalWrite(PIN_IN4, LOW);
    analogWrite(PIN_ENB, rightSpeed);
  } else if (rightSpeed < 0) {
    digitalWrite(PIN_IN3, LOW); digitalWrite(PIN_IN4, HIGH);
    analogWrite(PIN_ENB, abs(rightSpeed));
  } else {
    digitalWrite(PIN_IN3, LOW); digitalWrite(PIN_IN4, LOW);
    analogWrite(PIN_ENB, 255); 
  }
}

void handleRecovery() {
  if (lastKnownDirection == 1) driveMotors(TURN_SPEED, -TURN_SPEED);
  else driveMotors(-TURN_SPEED, TURN_SPEED);
}


void checkSonarSmart() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long duration = pulseIn(PIN_ECHO, HIGH, 15000); 

  if (duration == 0) {
    if (obstacleDistance > 20) {
        obstacleDistance = 200; 
    }
  } else {
    obstacleDistance = duration * 0.034 / 2;
  }
}
