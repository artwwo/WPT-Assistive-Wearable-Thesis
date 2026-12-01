// PIN ASSIGNMENTS
const int thumbPin  = 32;
const int indexPin  = 35;
const int middlePin = 34;
const int ringPin   = 39;   // SVN
const int pinkyPin  = 36;   // SVP

const int NUM_SAMPLES = 100;

// STRAIGHT CALIBRATION
int thumbStraight;
int indexStraight;
int middleStraight;
int ringStraight;
int pinkyStraight;

// BENT CALIBRATION
int thumbBent;
int indexBent;
int middleBent;
int ringBent;
int pinkyBent;

// AVERAGE ADC READING
int readAverage(int pin, int samples) {
  long total = 0;
  for (int i = 0; i < samples; i++) {
    total += analogRead(pin);
    delay(2);
  }
  return total / samples;
}

// NORMALIZE SENSOR
float normalizeFlex(
  int currentValue,
  int straightValue,
  int bentValue
) {
  if (bentValue == straightValue) {
    return 0.0;
  }
  float value =
    (float)(currentValue - straightValue) /
    (float)(bentValue - straightValue);
  if (value < -0.20) {
    value = -0.20;
  }
  if (value > 1.20) {
    value = 1.20;
  }
  return value;
}

// MESSAGE NAME
String getMessage(int label) {
  switch (label) {
    case 0:
      return "REST";
    case 1:
      return "HELP";
    case 2:
      return "WATER";
    case 3:
      return "PAIN";
    case 4:
      return "MEDICINE";
    case 5:
      return "HUNGRY";
    default:
      return "UNKNOWN";
  }
}

// COLLECT 100 SAMPLES
void collectSamples(int label) {
  Serial.println();
  Serial.println("====================================");
  Serial.print("GESTURE: ");
  Serial.println(getMessage(label));
  Serial.println();
  Serial.println("MAKE THE GESTURE NOW.");
  Serial.println("Hold it still.");
  Serial.println();
  Serial.println("Collection starts in 3 seconds...");
  delay(3000);
  Serial.println();
  Serial.println("START");
  Serial.println(
    "thumb,index,middle,ring,pinky,label"
  );

  // COLLECT 100 NORMALIZED SAMPLES
  for (int i = 0; i < NUM_SAMPLES; i++) {

    // READ RAW SENSOR VALUES
    int thumbRaw =
      readAverage(thumbPin, 5);
    int indexRaw =
      readAverage(indexPin, 5);
    int middleRaw =
      readAverage(middlePin, 5);
    int ringRaw =
      readAverage(ringPin, 5);
    int pinkyRaw =
      readAverage(pinkyPin, 5);

    // NORMALIZE SENSOR VALUES
    float thumbNorm = normalizeFlex(
      thumbRaw,
      thumbStraight,
      thumbBent
    );
    float indexNorm = normalizeFlex(
      indexRaw,
      indexStraight,
      indexBent
    );
    float middleNorm = normalizeFlex(
      middleRaw,
      middleStraight,
      middleBent
    );
    float ringNorm = normalizeFlex(
      ringRaw,
      ringStraight,
      ringBent
    );
    float pinkyNorm = normalizeFlex(
      pinkyRaw,
      pinkyStraight,
      pinkyBent
    );

    // CSV OUTPUT
    Serial.print(thumbNorm, 3);
    Serial.print(",");
    Serial.print(indexNorm, 3);
    Serial.print(",");
    Serial.print(middleNorm, 3);
    Serial.print(",");
    Serial.print(ringNorm, 3);
    Serial.print(",");
    Serial.print(pinkyNorm, 3);
    Serial.print(",");
    Serial.println(label);
    delay(20);
  }
  Serial.println("END");
  Serial.println();
  Serial.print("100 SAMPLES COMPLETE FOR ");
  Serial.println(getMessage(label));
  Serial.println();
  Serial.println("Choose next gesture:");
  Serial.println("0 = REST");
  Serial.println("1 = HELP");
  Serial.println("2 = WATER");
  Serial.println("3 = PAIN");
  Serial.println("4 = MEDICINE");
  Serial.println("5 = HUNGRY");
  Serial.println();
}

// SETUP
void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  delay(1000);
  Serial.println();
  Serial.println("====================================");
  Serial.println("NORMALIZED DATA COLLECTION");
  Serial.println("====================================");

  // STEP 1 - STRAIGHT CALIBRATION
  Serial.println();
  Serial.println("CALIBRATION STEP 1");
  Serial.println();
  Serial.println("KEEP ALL 5 FINGERS STRAIGHT.");
  Serial.println("Keep your hand still.");
  Serial.println();
  Serial.println("Measuring in 5 seconds...");
  delay(5000);
  thumbStraight =
    readAverage(thumbPin, 100);
  indexStraight =
    readAverage(indexPin, 100);
  middleStraight =
    readAverage(middlePin, 100);
  ringStraight =
    readAverage(ringPin, 100);
  pinkyStraight =
    readAverage(pinkyPin, 100);
  Serial.println();
  Serial.println("STRAIGHT POSITION SAVED");
  Serial.print("Thumb: ");
  Serial.println(thumbStraight);
  Serial.print("Index: ");
  Serial.println(indexStraight);
  Serial.print("Middle: ");
  Serial.println(middleStraight);
  Serial.print("Ring: ");
  Serial.println(ringStraight);
  Serial.print("Pinky: ");
  Serial.println(pinkyStraight);

  // STEP 2 - BENT CALIBRATION
  Serial.println();
  Serial.println("====================================");
  Serial.println("CALIBRATION STEP 2");
  Serial.println();
  Serial.println("MAKE A CLOSED FIST.");
  Serial.println("BEND ALL 5 FINGERS.");
  Serial.println();
  Serial.println("Measuring in 5 seconds...");
  delay(5000);
  thumbBent =
    readAverage(thumbPin, 100);
  indexBent =
    readAverage(indexPin, 100);
  middleBent =
    readAverage(middlePin, 100);
  ringBent =
    readAverage(ringPin, 100);
  pinkyBent =
    readAverage(pinkyPin, 100);
  Serial.println();
  Serial.println("BENT POSITION SAVED");
  Serial.print("Thumb: ");
  Serial.println(thumbBent);
  Serial.print("Index: ");
  Serial.println(indexBent);
  Serial.print("Middle: ");
  Serial.println(middleBent);
  Serial.print("Ring: ");
  Serial.println(ringBent);
  Serial.print("Pinky: ");
  Serial.println(pinkyBent);

  // READY
  Serial.println();
  Serial.println("====================================");
  Serial.println("CALIBRATION COMPLETE");
  Serial.println("====================================");
  Serial.println();
  Serial.println("SELECT GESTURE:");
  Serial.println();
  Serial.println("0 = REST");
  Serial.println("1 = HELP");
  Serial.println("2 = WATER");
  Serial.println("3 = PAIN");
  Serial.println("4 = MEDICINE");
  Serial.println("5 = HUNGRY");
  Serial.println();
  Serial.println(
    "Type a number and press ENTER."
  );
}

// LOOP
void loop() {
  if (Serial.available() > 0) {
    char command = Serial.read();
    if (
      command >= '0' &&
      command <= '5'
    ) {
      int label = command - '0';
      collectSamples(label);
    }
    while (Serial.available() > 0) {
      Serial.read();
    }
  }
}
