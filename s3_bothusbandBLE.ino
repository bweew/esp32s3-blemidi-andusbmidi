#include "Adafruit_TinyUSB.h"
#include <NimBLEDevice.h>

// ---------------- USB MIDI ----------------
Adafruit_USBD_MIDI usb_midi;

// ---------------- BLE MIDI ----------------
static NimBLEServer* pServer;
static NimBLECharacteristic* pMidiCharacteristic;

#define MIDI_SERVICE_UUID        "03B80E5A-EDE8-4B33-A751-6CE34EC4C700"
#define MIDI_CHARACTERISTIC_UUID "7772E5DB-3868-4112-A1A9-F2669D106BF3"

// Button
const int buttonPin = 47;
bool lastButtonState = HIGH;

// ---------------- Send MIDI ----------------
void sendUsbMidi(uint8_t status, uint8_t note, uint8_t velocity) {
  uint8_t msg[3] = {status, note, velocity};
  usb_midi.write(msg, 3);
}

void sendBleMidi(uint8_t status, uint8_t note, uint8_t velocity) {
  if (!pMidiCharacteristic) return;

  // BLE MIDI packet format:
  // [header, timestamp, status, note, velocity]
  // For simplicity we skip running status and timestamps.
  uint8_t packet[] = {
    0x80,        // header with timestampHigh (always 0x80 for now)
    0x80,        // timestampLow
    status, note, velocity
  };

  pMidiCharacteristic->setValue(packet, sizeof(packet));
  pMidiCharacteristic->notify();
}

void sendNoteOn(uint8_t note, uint8_t velocity = 100) {
  sendUsbMidi(0x90, note, velocity);
  sendBleMidi(0x90, note, velocity);
  Serial.printf("Note On: %d\n", note);
}

void sendNoteOff(uint8_t note) {
  sendUsbMidi(0x80, note, 0);
  sendBleMidi(0x80, note, 0);
  Serial.printf("Note Off: %d\n", note);
}

// ---------------- Setup ----------------
void setup() {
  Serial.begin(115200);
  pinMode(buttonPin, INPUT_PULLUP);

  // USB MIDI
  usb_midi.begin();
  Serial.println("ESP32-S3 USB MIDI Ready!");

  // BLE MIDI
  NimBLEDevice::init("ESP32-S3 MIDI");
  pServer = NimBLEDevice::createServer();

  NimBLEService* midiService = pServer->createService(MIDI_SERVICE_UUID);
  pMidiCharacteristic = midiService->createCharacteristic(
    MIDI_CHARACTERISTIC_UUID,
    NIMBLE_PROPERTY::NOTIFY | NIMBLE_PROPERTY::READ
  );

  midiService->start();
  NimBLEAdvertising* pAdvertising = NimBLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(MIDI_SERVICE_UUID);
  pAdvertising->start();

  Serial.println("ESP32-S3 BLE MIDI Ready!");
}

// ---------------- Loop ----------------
void loop() {
  bool buttonState = digitalRead(buttonPin);

  if (buttonState == LOW && lastButtonState == HIGH) {
    sendNoteOn(60);  // Press
  } else if (buttonState == HIGH && lastButtonState == LOW) {
    sendNoteOff(60); // Release
  }

  lastButtonState = buttonState;
  delay(5);
}
