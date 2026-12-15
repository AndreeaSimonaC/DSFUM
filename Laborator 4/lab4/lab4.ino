struct Light {
  byte pin;
  String effect;
  unsigned long duration;
  unsigned long startTime;
};

const int lightCount = 6;
Light lights[lightCount];

void initializeLights() {
  for (int i = 0; i < lightCount; i++) {
    lights[i] = {8 + i, "off", 0, 0};

    pinMode(lights[i].pin, OUTPUT);
    digitalWrite(lights[i].pin, LOW);
  }
}

void processCommand(String input) {
  input.trim();

  int first = input.indexOf(',');
  int second = input.indexOf(',', first + 1);

  if (first < 1 || second <= first + 1) {
    Serial.println("Invalid command format.");
    return;
  }

  int pin = input.substring(0, first).toInt();
  String effect = input.substring(first + 1, second);
  long duration = input.substring(second + 1).toInt();

  if (pin < 8 || pin > 13) {
    Serial.println("Select a pin from 8 to 13.");
    return;
  }

  if (effect != "fadein" && effect != "fadeout" &&
      effect != "fadeinout" && effect != "blink" &&
      effect != "off") {
    Serial.println("Unknown effect.");
    return;
  }

  if (duration <= 0 && effect != "off") {
    Serial.println("Invalid duration.");
    return;
  }

  Light &led = lights[pin - 8];

  led.effect = effect;
  led.duration = duration;
  led.startTime = millis();

  if (effect == "off") {
    digitalWrite(pin, LOW);
  }

  Serial.print("LED ");
  Serial.print(pin);
  Serial.print(" -> ");
  Serial.println(effect);
}

int getBrightness(String &effect, float progress) {
  if (effect == "fadein")
    return 255 * progress;

  if (effect == "fadeout")
    return 255 * (1 - progress);

  if (effect == "fadeinout")
    return 255 * (1 - abs(2 * progress - 1));

  if (effect == "blink")
    return progress < 0.5 ? 255 : 0;

  return 0;
}

void setBrightness(byte pin, int brightness) {
  unsigned long phase = micros() % 2000;
  unsigned long activeTime = map(brightness, 0, 255, 0, 2000);

  digitalWrite(pin, phase < activeTime ? HIGH : LOW);
}

void updateLights() {
  unsigned long now = millis();

  for (int i = 0; i < lightCount; i++) {
    Light &led = lights[i];

    if (led.effect == "off" || led.duration == 0)
      continue;

    unsigned long elapsed = now - led.startTime;
    unsigned long position = elapsed % led.duration;

    float progress = (float)position / led.duration;

    int brightness = getBrightness(led.effect, progress);

    setBrightness(led.pin, brightness);
  }
}

void setup() {
  Serial.begin(9600);

  initializeLights();

  Serial.println("LED CONTROLLER");
  Serial.println("Format: pin,effect,duration");
  Serial.println("Example: 10,blink,1000");
  Serial.println("Ready for commands.");
}

void loop() {
  static String input = "";

  if (Serial.available()) {
    char key = Serial.read();

    if (key == '\\n') {
      processCommand(input);
      input = "";
    } else if (key != '\\r') {
      input += key;
    }
  }

  updateLights();
}