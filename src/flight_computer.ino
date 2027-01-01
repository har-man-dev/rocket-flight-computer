#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <Adafruit_BMP3XX.h>
#include <MPU6050.h>

#define CS_PIN 17
#define LAUNCH_THRESHOLD 9000
#define LANDING_TIME 10000
#define SEA_LEVEL_HPA 1013.25

Adafruit_BMP3XX bmp;
MPU6050 mpu;
File dataFile;

bool launched = false;
bool landed = false;
unsigned long landingTimer = 0;
unsigned long lastFlush = 0;
float baseAltitude = 0;
int16_t restAZ = 0;
#define LANDING_ACCEL_MARGIN 1500
char filename[12];

// Kalman filter variables for altitude
float kalmanAlt = 0;
float kalmanErr = 1;
float processNoise = 0.01;
float measureNoise = 0.5;

float kalmanUpdate(float measurement) {
  float prediction = kalmanAlt;
  float predErr = kalmanErr + processNoise;
  float gain = predErr / (predErr + measureNoise);
  kalmanAlt = prediction + gain * (measurement - prediction);
  kalmanErr = (1 - gain) * predErr;
  return kalmanAlt;
}

// Moving average for accelerometer
#define ACCEL_SAMPLES 5
int16_t accelBuffer[ACCEL_SAMPLES];
int accelIndex = 0;

int16_t smoothAccel(int16_t newVal) {
  accelBuffer[accelIndex] = newVal;
  accelIndex = (accelIndex + 1) % ACCEL_SAMPLES;
  long sum = 0;
  for (int i = 0; i < ACCEL_SAMPLES; i++) sum += accelBuffer[i];
  return sum / ACCEL_SAMPLES;
}

void setup() {
  Serial.begin(115200);

  // Wait up to 3 seconds for the Serial Monitor, then carry on.
  // This will not hang when the board runs on a battery with no PC.
  unsigned long serialStart = millis();
  while (!Serial && millis() - serialStart < 3000) delay(10);

  // Pico pin setup (Philhower core)
  Wire.setSDA(4);
  Wire.setSCL(5);
  Wire.begin();

  SPI.setRX(16);   // MISO
  SPI.setCS(17);   // CS
  SPI.setSCK(18);  // CLK
  SPI.setTX(19);   // MOSI

  if (!bmp.begin_I2C()) {
    Serial.println(F("BMP fail"));
    while (1);
  }
  bmp.setTemperatureOversampling(BMP3_OVERSAMPLING_8X);
  bmp.setPressureOversampling(BMP3_OVERSAMPLING_4X);
  bmp.setIIRFilterCoeff(BMP3_IIR_FILTER_COEFF_3);
  bmp.setOutputDataRate(BMP3_ODR_50_HZ);

  mpu.initialize();
  mpu.setFullScaleAccelRange(MPU6050_ACCEL_FS_8);
  if (!mpu.testConnection()) {
    Serial.println(F("MPU fail"));
    while (1);
  }

  // Let the MPU6050 settle after initialization, and measure the actual
  // resting AZ value instead of assuming one. The first several readings
  // right after initialize()/setFullScaleAccelRange() can be noise spikes
  // large enough to falsely trigger launch detection, so read them here
  // and use them to calibrate a real baseline rather than logging them.
  int16_t junkAx, junkAy, junkAz, junkGx, junkGy, junkGz;
  for (int i = 0; i < 10; i++) {
    mpu.getMotion6(&junkAx, &junkAy, &junkAz, &junkGx, &junkGy, &junkGz);
    delay(20);
  }
  long azSum = 0;
  for (int i = 0; i < 20; i++) {
    mpu.getMotion6(&junkAx, &junkAy, &junkAz, &junkGx, &junkGy, &junkGz);
    azSum += junkAz;
    delay(20);
  }
  restAZ = azSum / 20;

  if (!SD.begin(CS_PIN)) {
    Serial.println(F("SD fail"));
    while (1);
  }

  int flightNum = 1;
  while (true) {
    snprintf(filename, sizeof(filename), "FLT%03d.csv", flightNum);
    if (!SD.exists(filename)) break;
    flightNum++;
  }

  dataFile = SD.open(filename, FILE_WRITE);
  if (dataFile) {
    dataFile.println(F("Time(ms),Altitude(m),RelativeAlt(m),SmoothedAlt(m),Temp(C),Pressure(hPa),AX,AY,AZ,SmoothedAZ,GX,GY,GZ"));
    // Force the slow first flush now, on the ground, instead of at launch.
    dataFile.flush();
  }

  Serial.println(F("Warming up sensors..."));
  for (int i = 0; i < 20; i++) {
    bmp.performReading();
    delay(100);
  }

  Serial.println(F("Calibrating base altitude..."));
  float altSum = 0;
  for (int i = 0; i < 30; i++) {
    bmp.performReading();
    altSum += bmp.readAltitude(SEA_LEVEL_HPA);
    delay(200);
  }
  baseAltitude = altSum / 30.0;
  kalmanAlt = baseAltitude;

  for (int i = 0; i < ACCEL_SAMPLES; i++) accelBuffer[i] = restAZ;

  Serial.print(F("Ready. File: "));
  Serial.println(filename);
  Serial.print(F("Base alt: "));
  Serial.println(baseAltitude);
  Serial.println(F("Waiting for launch..."));
}

void loop() {
  if (landed) return;

  int16_t ax, ay, az, gx, gy, gz;
  mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);
  bmp.performReading();

  float altitude = bmp.readAltitude(SEA_LEVEL_HPA);
  float relativeAlt = altitude - baseAltitude;
  float smoothedAlt = kalmanUpdate(altitude) - baseAltitude;
  int16_t smoothedAZ = smoothAccel(az);

  if (!launched) {
    static int launchCount = 0;
    if (abs(az) > LAUNCH_THRESHOLD) {
      launchCount++;
      if (launchCount >= 3) {
        launched = true;
        lastFlush = millis();  // start the 1 second flush timer at launch, not at boot
        Serial.println(F("LAUNCHED"));
      }
    } else {
      launchCount = 0;
      Serial.print(F("AZ: "));
      Serial.print(az);
      Serial.print(F(" Smoothed: "));
      Serial.print(smoothedAZ);
      Serial.print(F(" Alt: "));
      Serial.println(relativeAlt);
      delay(100);
      return;
    }
  }

  if (dataFile) {
    dataFile.print(millis()); dataFile.print(",");
    dataFile.print(altitude); dataFile.print(",");
    dataFile.print(relativeAlt); dataFile.print(",");
    dataFile.print(smoothedAlt); dataFile.print(",");
    dataFile.print(bmp.temperature); dataFile.print(",");
    dataFile.print(bmp.pressure / 100.0); dataFile.print(",");
    dataFile.print(ax); dataFile.print(",");
    dataFile.print(ay); dataFile.print(",");
    dataFile.print(az); dataFile.print(",");
    dataFile.print(smoothedAZ); dataFile.print(",");
    dataFile.print(gx); dataFile.print(",");
    dataFile.print(gy); dataFile.print(",");
    dataFile.println(gz);
    if (millis() - lastFlush >= 1000) {
      dataFile.flush();
      lastFlush = millis();
    }
  }

  if (launched && abs(smoothedAlt) < 5 && abs(az - restAZ) < LANDING_ACCEL_MARGIN) {
    if (landingTimer == 0) landingTimer = millis();
    if (millis() - landingTimer > LANDING_TIME) {
      landed = true;
      dataFile.close();
      Serial.println(F("LANDED. Logging stopped."));
    }
  } else {
    landingTimer = 0;
  }
}
