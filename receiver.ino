#include <SPI.h>
#include <mcp2515.h>
#include <LiquidCrystal_I2C.h>

#define MCP2515_CS_PIN   10
#define BUZZER_PIN       3

#define BIT_SENSOR_OK    0
#define BIT_TEMP_WARNING 3

MCP2515 mcp2515(MCP2515_CS_PIN);
struct can_frame canMsg;
LiquidCrystal_I2C lcd(0x27, 16, 2);   // 0x27, or 0x3F on some backpacks

void setup() {
    SPI.begin();

    mcp2515.reset();
    mcp2515.setBitrate(CAN_500KBPS, MCP_8MHZ);
    mcp2515.setNormalMode();

    lcd.init();
    lcd.backlight();

    pinMode(BUZZER_PIN, OUTPUT);
}

void loop() {
    if (mcp2515.readMessage(&canMsg) == MCP2515::ERROR_OK) {
        int humidity    = canMsg.data[0];
        int temperature = canMsg.data[1];
        uint8_t status  = canMsg.data[2];

        if (status & (1 << BIT_SENSOR_OK)) {
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Humidity: ");
            lcd.print(humidity);
            lcd.print(" %");
            lcd.setCursor(0, 1);
            lcd.print("Temp: ");
            lcd.print(temperature);
            lcd.print(" C");
        } else {
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Sensor");
            lcd.setCursor(0, 1);
            lcd.print("error :(");
        }

        if (status & (1 << BIT_TEMP_WARNING)) {
            tone(BUZZER_PIN, 3000);
        } else {
            noTone(BUZZER_PIN);
        }
    }
}
