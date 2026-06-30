#include <SPI.h>
#include <mcp2515.h>
#include <DHT.h>

#define DHT_PIN            A0
#define MCP2515_CS_PIN     10
#define CAN_MSG_ID         0x036
#define STALE_TIMEOUT_MS   3000
#define TEMP_WARNING_LIMIT 35     // deg C

// status byte (data[2]) bit positions
#define BIT_SENSOR_OK       0
#define BIT_HUMIDITY_VALID  1
#define BIT_TEMP_VALID      2
#define BIT_TEMP_WARNING    3

DHT dht(DHT_PIN, DHT11);
struct can_frame canMsg;
MCP2515 mcp2515(MCP2515_CS_PIN);

unsigned long lastGoodRead = 0;

void setup() {
    Serial.begin(9600);
    SPI.begin();
    dht.begin();

    mcp2515.reset();
    mcp2515.setBitrate(CAN_500KBPS, MCP_8MHZ);   // 8MHz must match the module's crystal
    mcp2515.setNormalMode();
}

void loop() {
    float h = dht.readHumidity();
    float t = dht.readTemperature();

    bool h_valid = !isnan(h);
    bool t_valid = !isnan(t);

    if (h_valid && t_valid) {
        lastGoodRead = millis();
    }
    // the DHT lib can keep returning the last good value, so fall back on a timeout
    bool stale = (millis() - lastGoodRead) > STALE_TIMEOUT_MS;

    uint8_t status = 0;
    if (h_valid) status |= (1 << BIT_HUMIDITY_VALID);
    if (t_valid) status |= (1 << BIT_TEMP_VALID);
    if (h_valid && t_valid && !stale) status |= (1 << BIT_SENSOR_OK);
    if (t_valid && t > TEMP_WARNING_LIMIT) status |= (1 << BIT_TEMP_WARNING);

    Serial.print("H: ");   Serial.print(h);
    Serial.print("  T: ");  Serial.println(t);

    canMsg.can_id  = CAN_MSG_ID;
    canMsg.can_dlc = 8;
    canMsg.data[0] = (uint8_t)h;
    canMsg.data[1] = (uint8_t)t;
    canMsg.data[2] = status;
    canMsg.data[3] = 0;
    canMsg.data[4] = 0;
    canMsg.data[5] = 0;
    canMsg.data[6] = 0;
    canMsg.data[7] = 0;

    mcp2515.sendMessage(&canMsg);
    delay(1000);
}
