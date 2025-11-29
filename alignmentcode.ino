#include <PS2Keyboard.h>
#include <LiquidCrystal.h>
#include <Wire.h>

#define LASERPIN 8      // Pin connected to Laser Module
#define DataPin 3       // PS2 Keyboard Data Pin
#define IRQpin 2        // PS2 Keyboard Clock Pin
#define BUZZERPIN A3    // Pin connected to Buzzer
#define SOLARPIN A1     // LDR / Solar Panel
#define THRESHOLD 60    // Laser Detection Threshold

PS2Keyboard keyboard;
LiquidCrystal lcd(7, 6, 4, 5, 10, 11);  // Pin configuration for the Arduino Nano

String message = "";  // Store full received message
bool clearMessage = false;  // Track if new message is starting
bool laserState = false;    // Track the state of the laser

void setup() {
  pinMode(LASERPIN, OUTPUT);
  pinMode(BUZZERPIN, OUTPUT);  // Set buzzer pin as output
  pinMode(SOLARPIN, INPUT);
  
  Serial.begin(9600);
  keyboard.begin(DataPin, IRQpin, PS2Keymap_US);  // Initialize keyboard
  lcd.begin(16, 2);    // LCD with 16 columns and 2 rows
  // lcd.backlight();     // Uncomment if your LCD has a backlight

  // Print a static message to the LCD
  lcd.setCursor(0, 0);      // Set cursor to first row, first column
  lcd.print("Lifi Project");  // Print message on the first row
  delay(2000);
  lcd.setCursor(0, 0);      // Set cursor to second row, first column
  lcd.print("Type Your Message");  // Print message on the second row
}

void loop() {
  // Check for keyboard input to send messages
  if (keyboard.available()) {
    char c = keyboard.read();  // Read key press

    if (c == PS2_ENTER) {  // If ENTER is pressed, send message
      Serial.println("\nENTER pressed. Sending via Laser...");
      sendMessage(message);
      lcd.clear();  // Clear the LCD
      lcd.setCursor(0, 0);
      lcd.print("Sent: ");  // Display sent message
      lcd.setCursor(0, 1);
      lcd.print(message); 
      message = "";  // Clear the stored message
      Serial.println("Message sent via Laser!\n");
      delay(2000);  // Wait for 2 seconds to show the sent message
      lcd.clear();  // Clear the LCD after showing the message
      lcd.setCursor(0, 0);      // Set cursor to second row, first column
      lcd.print("Type Your Message");
    } else if (c == PS2_BACKSPACE) {  // Handle backspace
      if (message.length() > 0) {
        message.remove(message.length() - 1);  // Remove last character
        lcd.setCursor(0, 1);  // Set cursor to second row
        lcd.print("                ");  // Clear the second row
        lcd.setCursor(0, 1);  // Reset cursor to second row
        lcd.print(message);  // Display updated message
      }
    } else if (c == '@') {  // Toggle laser on/off when '@' is pressed
      laserState = !laserState;  // Toggle the laser state
      digitalWrite(LASERPIN, laserState ? HIGH : LOW);  // Set laser state
      Serial.print("Laser is now: ");
      Serial.println(laserState ? "ON" : "OFF");
    } else {
      message += c;  // Append typed character to message
      lcd.setCursor(0, 1);  // Set cursor to second row
      lcd.print(message);  // Display current message
    }
    delay(50);  // Debounce delay
  }

  // Check for received messages via solar panel
  int reading = analogRead(SOLARPIN);
  if (reading > THRESHOLD) {  // Laser detected
    int bits[8];  // Store received bits
    delay(15);  // Sync with transmission timing

    for (int i = 0; i < 8; i++) {
      bits[i] = (analogRead(SOLARPIN) > THRESHOLD) ? 1 : 0;
      delay(15);  // Same delay as transmitter
    }

    int asciiValue = 0;
    for (int j = 0; j < 8; j++) {
      asciiValue |= (bits[j] << (7 - j));  // Convert MSB first
    }

    char receivedChar = char(asciiValue);
    Serial.print("Received Character: ");
    Serial.println(receivedChar);

    // If a new message starts, clear the LCD
    if (receivedChar == '1') {
      clearMessage = true;  // Set flag to clear the message
      message = "";         // Reset the message string
      lcd.clear();          // Clear the LCD screen
      lcd.setCursor(0, 0);  // Reset cursor
      lcd.print("New Message");
      delay(1000);           // Wait before starting the new message
    } else {
      if (clearMessage) {
        message = "";        // If message should be cleared, reset it
        clearMessage = false; // Reset the flag
      }
      message += receivedChar;  // Append received character to message

      // Display full message on LCD
      lcd.setCursor(0, 1);  // Second row
      lcd.print("                "); // Clear previous message
      lcd.setCursor(0, 1);
      lcd.print(message);  // Show full message
    }
  }
}

void sendMessage(String myText) {
  int length = myText.length();

  for (int n = 0; n < length; n++) {
    int asciiValue = int(myText[n]);  // Convert character to ASCII

    Serial.print("Sending Character: ");
    Serial.print(myText[n]);
    Serial.print(" -> ASCII: ");
    Serial.println(asciiValue);

    // **Send Start Bit** (Always HIGH)
    digitalWrite(LASERPIN, HIGH);
    delay(15);

    // **Send 8-bit Binary Data**
    for (int i = 7; i >= 0; i--) {
      int bitValue = (asciiValue >> i) & 1;  // Extract each bit (MSB first)
      digitalWrite(LASERPIN, bitValue);
      Serial.print(bitValue);  // Debugging
      delay(15);  // **Ensure receiver can detect it properly**
    }

    // **Turn OFF Laser after each character**
    digitalWrite(LASERPIN, LOW);
    Serial.println();  // New line for readability
    delay(50);  // Small gap between characters
  }

  // Sound the buzzer to indicate message sent
  tone(BUZZERPIN, 1000, 1000);
}
