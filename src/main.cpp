#include <Arduino.h>
#include <DHT.h>
#include <RF24.h>
#include <SPI.h>

// Sensores
#define DHTPIN 14
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

#define AQ_A0 12
#define AQ_D0 13

#define TRIG_PIN 27
#define ECHO_PIN 26

// L298N
#define ENA 21
#define IN1 16
#define IN2 17
#define IN3 25
#define IN4 32
#define ENB 33

// NRF24L01+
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

char comandoMotor = 'Q';
unsigned long ultimoEnvioSensores = 0;
const unsigned long intervaloEnvioSensores = 200;

void detenerMotores();
void avanzar();
void retroceder();
void girarIzquierda();
void girarDerecha();
void aplicarComando(char cmd);
SensorData leerSensores();

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("[BOOT] Iniciando nodo vehiculo NRF24...");

  dht.begin();

  pinMode(AQ_A0, INPUT);
  pinMode(AQ_D0, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  detenerMotores();
  Serial.println("[MOTOR] Motores detenidos al iniciar");

  SPI.begin();
  if (!radio.begin()) {
    Serial.println("[RF24] Error inicializando NRF24");
    while (true) {
      delay(1000);
    }
  }

  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_250KBPS);
  radio.setChannel(108);
  radio.setRetries(5, 15);
  radio.setAutoAck(true);
  radio.openWritingPipe(sensorAddress);
  radio.openReadingPipe(1, comandoAddress);
  radio.startListening();

  Serial.print("[RF24] Chip conectado: ");
  Serial.println(radio.isChipConnected() ? "SI" : "NO");
  radio.printDetails();

  Serial.println("[RF24] NRF24 listo");
  Serial.println("[RF24] Esperando comandos W/A/S/D/Q");
}

void loop() {
  if (radio.available()) {
    while (radio.available()) {
      radio.read(&comandoMotor, sizeof(comandoMotor));
    }
    Serial.print("[RF24] Comando recibido: ");
    Serial.println(comandoMotor);
    aplicarComando(comandoMotor);
  }

  unsigned long ahora = millis();
  if (ahora - ultimoEnvioSensores >= intervaloEnvioSensores) {
    ultimoEnvioSensores = ahora;

    SensorData datos = leerSensores();

    radio.stopListening();
    bool enviado = radio.write(&datos, sizeof(datos));
    radio.startListening();

    Serial.print("[SENSORES] T=");
    Serial.print(datos.temperatura);
    Serial.print("C H=");
    Serial.print(datos.humedad);
    Serial.print("% A0=");
    Serial.print(datos.aireAnalogico);
    Serial.print(" D0=");
    Serial.print(datos.aireDigital);
    Serial.print(" Dist=");
    Serial.print(datos.distancia);
    Serial.print("cm | TX=");
    Serial.println(enviado ? "OK" : "FAIL");
  }
}

SensorData leerSensores() {
  SensorData datos;
  datos.humedad = dht.readHumidity();
  datos.temperatura = dht.readTemperature();
  datos.aireAnalogico = analogRead(AQ_A0);
  datos.aireDigital = digitalRead(AQ_D0);

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duracion = pulseIn(ECHO_PIN, HIGH, 30000);
  datos.distancia = duracion * 0.034 / 2.0;

  return datos;
}

void aplicarComando(char cmd) {
  switch (toupper(cmd)) {
    case 'W': avanzar(); break;
    case 'S': retroceder(); break;
    case 'A': girarIzquierda(); break;
    case 'D': girarDerecha(); break;
    case 'Q': detenerMotores(); break;
    default:
      Serial.println("[MOTOR] Comando desconocido, motores detenidos");
      detenerMotores();
      break;
  }
}

void avanzar() {
  Serial.println("[MOTOR] Avanzando");
  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void retroceder() {
  Serial.println("[MOTOR] Retrocediendo");
  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void girarIzquierda() {
  Serial.println("[MOTOR] Girando a la izquierda");
  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void girarDerecha() {
  Serial.println("[MOTOR] Girando a la derecha");
  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void detenerMotores() {
  Serial.println("[MOTOR] Detenido");
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  digitalWrite(ENA, LOW);
  digitalWrite(ENB, LOW);
}