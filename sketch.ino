// SMART LIGHT SYSTEM - WOKWI SIMULATION VERSION
// Simplified version without ESP8266 and Blynk for Wokwi simulation

// Pin definitions
int ldr = A5;           // LDR PIN
int pir = 2;            // HC-SR501 PIN
int modeButton = 3;     // ModeButton PIN
int ledButton = 4;      // LedButton PIN
int led = 13;           // LED PIN
int ledAutoMode = 12;   // LED AutoMode PIN

// Define constants
#define DEFAULT_BRIGHTNESS 500
#define DEBOUNCE_DELAY 50

// System variables
int manualModeOn = 0;
boolean ledState = false;
int modeButtonState = 0;
int lastModeButtonState = 0;
int ledButtonState = 0;
int lastLedButtonState = 0;
int brightness = DEFAULT_BRIGHTNESS;

// Debounce timing
unsigned long lastModeDebounceTime = 0;
unsigned long lastLedDebounceTime = 0;
unsigned long lastLCDUpdate = 0;
const unsigned long LCD_UPDATE_INTERVAL = 1000;

void setup() {
  // Initialize Serial for monitoring
  Serial.begin(9600);
  Serial.println("=================================");
  Serial.println("  SMART LIGHT SYSTEM - WOKWI");
  Serial.println("=================================");
  Serial.println("System Starting...");
  
  // Initialize pins
  pinMode(ledAutoMode, OUTPUT);
  pinMode(led, OUTPUT);
  pinMode(pir, INPUT);
  pinMode(ldr, INPUT);
  pinMode(modeButton, INPUT_PULLUP);  // Using internal pull-up
  pinMode(ledButton, INPUT_PULLUP);   // Using internal pull-up
  
  // Initial LED states
  digitalWrite(ledAutoMode, HIGH);  // Start in Auto mode
  digitalWrite(led, LOW);
  
  Serial.println("System Ready!");
  Serial.println("Mode: AUTO");
  Serial.println("---------------------------------");
  printInstructions();
}

void loop() {
  // Main control logic
  if (manualModeOn == 0) {
    autoMode();
  }
  
  // Button control
  buttonControl();
  
  // Update LED states
  ledStateUpdate();
  
  // Print status periodically
  if (millis() - lastLCDUpdate >= LCD_UPDATE_INTERVAL) {
    lastLCDUpdate = millis();
    printStatus();
  }
  
  delay(10);  // Small delay to prevent excessive CPU usage
}

// Auto mode logic
void autoMode() {
  int ldrValue = analogRead(ldr);
  int pirValue = digitalRead(pir);
  
  // LED turns ON when it's dark AND motion detected
  if (ldrValue < brightness && pirValue == HIGH) {
    ledState = true;
  } else {
    ledState = false;
  }
}

// Manual mode - LED controlled only by user
void manualMode() {
  // In manual mode, LED state is only changed by button press
  // No automatic control
}

// Handle button inputs with debouncing
void buttonControl() {
  // Mode button control (with debouncing)
  int reading = digitalRead(modeButton);
  
  if (reading != lastModeButtonState) {
    lastModeDebounceTime = millis();
  }
  
  if ((millis() - lastModeDebounceTime) > DEBOUNCE_DELAY) {
    if (reading != modeButtonState) {
      modeButtonState = reading;
      
      if (modeButtonState == LOW) {  // Button pressed (pull-up, so LOW when pressed)
        manualModeOn = !manualModeOn;
        
        Serial.println("\n*** MODE CHANGED ***");
        if (manualModeOn) {
          Serial.println("Mode: MANUAL");
        } else {
          Serial.println("Mode: AUTO");
        }
        Serial.println("---------------------------------");
      }
    }
  }
  lastModeButtonState = reading;
  
  // LED button control (with debouncing)
  reading = digitalRead(ledButton);
  
  if (reading != lastLedButtonState) {
    lastLedDebounceTime = millis();
  }
  
  if ((millis() - lastLedDebounceTime) > DEBOUNCE_DELAY) {
    if (reading != ledButtonState) {
      ledButtonState = reading;
      
      if (ledButtonState == LOW) {  // Button pressed
        ledState = !ledState;
        manualModeOn = 1;  // Switch to manual mode
        
        Serial.println("\n*** LED TOGGLED ***");
        Serial.println("Mode: MANUAL (switched)");
        Serial.print("LED: ");
        Serial.println(ledState ? "ON" : "OFF");
        Serial.println("---------------------------------");
      }
    }
  }
  lastLedButtonState = reading;
}

// Update physical LED states
void ledStateUpdate() {
  // Main LED
  digitalWrite(led, ledState ? HIGH : LOW);
  
  // Auto mode indicator LED
  digitalWrite(ledAutoMode, manualModeOn ? LOW : HIGH);
}

// Print system status to Serial Monitor
void printStatus() {
  int ldrValue = analogRead(ldr);
  int pirValue = digitalRead(pir);
  
  Serial.println("\n========== STATUS ==========");
  Serial.print("Mode: ");
  Serial.println(manualModeOn ? "MANUAL" : "AUTO");
  
  Serial.print("Light Sensor (LDR): ");
  Serial.print(ldrValue);
  Serial.print(" (Threshold: ");
  Serial.print(brightness);
  Serial.print(") - ");
  Serial.println(ldrValue < brightness ? "DARK" : "BRIGHT");
  
  Serial.print("Motion Sensor (PIR): ");
  Serial.println(pirValue ? "DETECTED" : "No motion");
  
  Serial.print("Main LED: ");
  Serial.println(ledState ? "ON ●" : "OFF ○");
  
  Serial.print("Auto LED: ");
  Serial.println(manualModeOn ? "OFF" : "ON");
  
  Serial.println("============================\n");
}

// Print usage instructions
void printInstructions() {
  Serial.println("\n*** HOW TO USE ***");
  Serial.println("1. Mode Button (Pin 3): Switch AUTO/MANUAL");
  Serial.println("2. LED Button (Pin 4): Toggle LED (switches to MANUAL)");
  Serial.println("3. LDR (Pin A5): Light sensor (lower = darker)");
  Serial.println("4. PIR (Pin 2): Motion sensor");
  Serial.println("\nAUTO MODE:");
  Serial.println("  LED ON when: LDR < 500 AND Motion detected");
  Serial.println("\nMANUAL MODE:");
  Serial.println("  LED controlled by LED Button only");
  Serial.println("---------------------------------\n");
}

// Optional: Serial commands for testing
void serialEvent() {
  if (Serial.available()) {
    char cmd = Serial.read();
    switch(cmd) {
      case 'm':
      case 'M':
        manualModeOn = !manualModeOn;
        Serial.print("Mode switched to: ");
        Serial.println(manualModeOn ? "MANUAL" : "AUTO");
        break;
      case 'l':
      case 'L':
        ledState = !ledState;
        manualModeOn = 1;
        Serial.print("LED: ");
        Serial.println(ledState ? "ON" : "OFF");
        break;
      case 's':
      case 'S':
        printStatus();
        break;
      case 'h':
      case 'H':
        printInstructions();
        break;
      case '+':
        brightness = min(brightness + 100, 1023);
        Serial.print("Brightness threshold: ");
        Serial.println(brightness);
        break;
      case '-':
        brightness = max(brightness - 100, 0);
        Serial.print("Brightness threshold: ");
        Serial.println(brightness);
        break;
    }
  }
}
