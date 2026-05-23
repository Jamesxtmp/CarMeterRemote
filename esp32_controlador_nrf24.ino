#include <Arduino.h>
#include <SPI.h>
#include <RF24.h>

#define CE_PIN 4
#define CSN_PIN 15

RF24 radio(CE_PIN, CSN_PIN);
const uint8_t comandoAddress[6] = "CMD01";
const uint8_t sensorAddress[6] = "SNS01";

struct SensorData {
  float temperatura;
  float humedad;
  int aireAnalogico;
  int aireDigital;
  float distancia;
};

unsigned long ultimoEnvio = 0;
const unsigned long intervaloEnvio = 100;
char comando = 'Q';

void setup() {
  Serial.begin(115200);
  SPI.begin();

  if (!radio.begin()) {
    Serial.println("Error inicializando NRF24");
    while (true) {
      delay(1000);
    }
  }

  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_250KBPS);
  radio.setChannel(108);
  radio.openWritingPipe(comandoAddress);
  radio.openReadingPipe(1, sensorAddress);
  radio.stopListening();

  Serial.println("ESP32 controladora NRF24 lista");
  Serial.println("Envía W, A, S, D o Q desde el monitor serial");
}

void loop() {
  if (Serial.available() > 0) {
    comando = Serial.read();
    radio.stopListening();
    radio.write(&comando, sizeof(comando));
    radio.startListening();
  }

  if (radio.available()) {
    SensorData datos;
    radio.read(&datos, sizeof(datos));

    Serial.print("T: ");
    Serial.print(datos.temperatura);
    Serial.print(" C | H: ");
    Serial.print(datos.humedad);
    Serial.print(" % | A0: ");
    Serial.print(datos.aireAnalogico);
    Serial.print(" | D0: ");
    Serial.print(datos.aireDigital);
    Serial.print(" | Dist: ");
    Serial.print(datos.distancia);
    Serial.println(" cm");
  }
}
