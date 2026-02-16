#include <Arduino.h>

// --- Pin Definitions ---
const int PIN_POT = 0;    // Analog Input (Potentiometer)
const int PIN_LED = 4;    // PWM Output (External LED)
const int PIN_BUTTON = 5; // Digital Input (Button)

// --- Variables ---
bool ledEnabled = true;         // Track if the LED is logically ON
int lastButtonState = HIGH;     // Previous reading from the button pin
unsigned long lastDebounceTime = 0;  // Last time the output pin was toggled
unsigned long debounceDelay = 50;    // The debounce time; increase if the output flickers

void setup() {
    // Initialize Serial for debugging
    Serial.begin(115200);
    delay(1000);
    Serial.println("ESP32-C6 Smart Dimmer Starting...");

    // Initialize Pins
    pinMode(PIN_LED, OUTPUT);
    pinMode(PIN_BUTTON, INPUT_PULLUP); // Use internal resistor, button connects to GND
    // Note: Analog pins do not need pinMode() setup on ESP32 usually, but it's safe defaults.
}

void loop() {
    // --- 1. Read Button with Debouncing ---
    int reading = digitalRead(PIN_BUTTON);

    // If the switch changed, due to noise or pressing:
    if (reading != lastButtonState) {
        // Reset the debouncing timer
        lastDebounceTime = millis();
    }

    if ((millis() - lastDebounceTime) > debounceDelay) {
        // If the reading has been there for longer than the debounce
        // delay, take it as the actual current state:

        // Only toggle if the button is pressed (LOW due to INPUT_PULLUP)
        // We use a static variable to track the *logical* state of the button press
        static int buttonState = HIGH;
        if (reading != buttonState) {
            buttonState = reading;

            if (buttonState == LOW) {
                ledEnabled = !ledEnabled; // Toggle LED state
                Serial.println(ledEnabled ? "System: ON" : "System: OFF");
            }
        }
    }
    lastButtonState = reading;

    // --- 2. Read Potentiometer ---
    // ESP32 ADC resolution is 12-bit (0-4095) by default
    int potValue = analogRead(PIN_POT);
    
    // Map to PWM range (0-255)
    // We map 0-4095 -> 0-255
    int brightness = map(potValue, 0, 4095, 0, 255);

    // --- 3. Control LED ---
    if (ledEnabled) {
        analogWrite(PIN_LED, brightness);
        
        // Print debug info every 500ms to avoid spamming
        static unsigned long lastPrint = 0;
        if (millis() - lastPrint > 500) {
            Serial.printf("Pot: %d | Brightness: %d | LED: ON\n", potValue, brightness);
            lastPrint = millis();
        }
    } else {
        analogWrite(PIN_LED, 0); // Turn off
        
        static unsigned long lastPrint = 0;
        if (millis() - lastPrint > 500) {
            Serial.println("System OFF (Press Button to Turn On)");
            lastPrint = millis();
        }
    }
    
    delay(10); // Short delay for stability
}
