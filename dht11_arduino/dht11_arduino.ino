#include <DHT.h>

#define DHTPIN 8        // Data pin connected to DHT
#define DHTTYPE DHT11  // Change to DHT22 if using DHT22

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);
  dht.begin();          // Initialize DHT sensor
}

void loop() {
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature(); // Celsius



  Serial.print("Temperature = ");
  Serial.print(temperature);
  Serial.print(" °C | ");

  Serial.print("Humidity = ");
  Serial.print(humidity);
  Serial.println(" %");


  delay(2000); // 2 seconds delay
}
