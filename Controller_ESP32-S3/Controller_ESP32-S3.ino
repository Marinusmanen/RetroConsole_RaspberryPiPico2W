#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#define DEVICE_NAME "MaCo1"

#define SERVICE_UUID        "a2d70c10-4b21-4e85-9132-3913297740af"
#define CHARACTERISTIC_UUID "a2d70c11-4c21-4e82-9132-0938215640dd"

#define BUTTON_PIN_1 18

#define LED_RED_PIN   11
#define LED_GREEN_PIN 13
#define LED_BLUE_PIN  14

BLEServer* controllerServer = nullptr;
BLEService* controllerService = nullptr;
BLECharacteristic* controllerCharacteristic = nullptr;

bool previousButtonState = HIGH;
bool picoConnected = false;
bool restartAdvertising = false;

enum ControllerState
{
    STATE_STARTING,
    STATE_SEARCHING,
    STATE_CONNECTED,
    STATE_ERROR
};

ControllerState controllerState = STATE_STARTING;

unsigned long previousBlinkTime = 0;
const unsigned long blinkInterval = 500;

bool blueLedState = false;


// ==================================================
// Functieprototypes
// ==================================================

void CheckButtonPin1();

void setRgbLed(
    bool red,
    bool green,
    bool blue
);

void updateControllerLed();


// ==================================================
// BLE-callbacks
// ==================================================

class ControllerServerCallbacks : public BLEServerCallbacks
{
    void onConnect(BLEServer* server) override
    {
        (void)server;

        picoConnected = true;
        controllerState = STATE_CONNECTED;
    }

    void onDisconnect(BLEServer* server) override
    {
        (void)server;

        picoConnected = false;
        controllerState = STATE_SEARCHING;

        blueLedState = false;
        previousBlinkTime = millis();

        restartAdvertising = true;
    }
};


// ==================================================
// Setup
// ==================================================

void setup()
{
    Serial.begin(115200);

    pinMode(BUTTON_PIN_1, INPUT_PULLUP);

    pinMode(LED_RED_PIN, OUTPUT);
    pinMode(LED_GREEN_PIN, OUTPUT);
    pinMode(LED_BLUE_PIN, OUTPUT);

    controllerState = STATE_STARTING;
    updateControllerLed();

    // Bluetooth initialiseren
    BLEDevice::init(DEVICE_NAME);

    // BLE-server maken
    controllerServer = BLEDevice::createServer();

    controllerServer->setCallbacks(
        new ControllerServerCallbacks()
    );

    // Controller-service maken
    controllerService =
        controllerServer->createService(
            SERVICE_UUID
        );

// Input-characteristic maken (Nu met expliciete READ en WRITE permissies!)
    controllerCharacteristic =
        controllerService->createCharacteristic(
            CHARACTERISTIC_UUID,
            BLECharacteristic::PROPERTY_READ |
            BLECharacteristic::PROPERTY_NOTIFY
        );

    // Voeg de descriptor toe én zet de permissies expliciet open voor de Pico
    BLE2902* p2902Descriptor = new BLE2902();
    p2902Descriptor->setNotifications(true);
    
    // Dit dwingt af dat de Pico de switch mag omzetten (schrijven)
    p2902Descriptor->setAccessPermissions(ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE);
    
    controllerCharacteristic->addDescriptor(p2902Descriptor);

    controllerCharacteristic->setValue("Ready");

  // Advertising configureren (aangepaste methode)
  BLEAdvertising* advertising = BLEDevice::getAdvertising();
  
  // Voeg de service UUID toe aan het actieve advertentiepakket (niet alleen de scan response)
  advertising->addServiceUUID(SERVICE_UUID);
  
  // Belangrijk: zet scan response uit of configureer hem minimaal. 
  // We zetten hem nu uit om uitlijningsfouten in de pakketgrootte te voorkomen.
  advertising->setScanResponse(false); 
  
  // Help apparaten zoals de Pico om sneller te verbinden door intervallen mee te geven
  advertising->setMinPreferred(0x06);  // functionaliteit voor iOS/andere clients om snel te connecten
  advertising->setMinPreferred(0x12);

  BLEDevice::startAdvertising();

  controllerState = STATE_SEARCHING;

  Serial.println("MaCo1 is gestart");
  Serial.println("Wachten op Pico...");
}


// ==================================================
// Loop
// ==================================================

void loop()
{
    if (restartAdvertising)
    {
        restartAdvertising = false;

        delay(100);
        BLEDevice::startAdvertising();
    }

    updateControllerLed();
    CheckButtonPin1();
}


// ==================================================
// Knop uitlezen
// ==================================================

void CheckButtonPin1()
{
    bool currentButtonState =
        digitalRead(BUTTON_PIN_1);

    if (currentButtonState == previousButtonState)
    {
        return;
    }

    // Eenvoudige debounce
    delay(20);

    currentButtonState =
        digitalRead(BUTTON_PIN_1);

    if (currentButtonState == previousButtonState)
    {
        return;
    }

    if (currentButtonState == LOW)
    {
        Serial.println("Button pressed");

        controllerCharacteristic->setValue(
            "Button Pressed"
        );

        if (picoConnected)
        {
            controllerCharacteristic->notify();
        }
    }
    else
    {
        Serial.println("Button released");

        controllerCharacteristic->setValue(
            "Button Released"
        );

        if (picoConnected)
        {
            controllerCharacteristic->notify();
        }
    }

    previousButtonState = currentButtonState;
}


// ==================================================
// RGB-led
// ==================================================

void setRgbLed(
    bool red,
    bool green,
    bool blue
)
{
    digitalWrite(
        LED_RED_PIN,
        red ? HIGH : LOW
    );

    digitalWrite(
        LED_GREEN_PIN,
        green ? HIGH : LOW
    );

    digitalWrite(
        LED_BLUE_PIN,
        blue ? HIGH : LOW
    );
}

void updateControllerLed()
{
    switch (controllerState)
    {
        case STATE_STARTING:
        {
            setRgbLed(
                true,
                false,
                false
            );

            break;
        }

        case STATE_SEARCHING:
        {
            if (
                millis() - previousBlinkTime
                >= blinkInterval
            )
            {
                previousBlinkTime = millis();
                blueLedState = !blueLedState;
            }

            setRgbLed(
                false,
                false,
                blueLedState
            );

            break;
        }

        case STATE_CONNECTED:
        {
            setRgbLed(
                false,
                true,
                false
            );

            break;
        }

        case STATE_ERROR:
        {
            setRgbLed(
                true,
                false,
                false
            );

            break;
        }
    }
}