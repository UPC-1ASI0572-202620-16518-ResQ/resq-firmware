#pragma once
inline float dhtTemperature = 24.0f, dhtHumidity = 50.0f;
constexpr int DHT22 = 22;
class DHT {
public:
    DHT(int, int) {}
    void begin() {}
    float readTemperature(bool) const { return dhtTemperature; }
    float readHumidity() const { return dhtHumidity; }
};
