#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

void aoReceber(char *, byte *, unsigned int);
void tratarJson(String mensagem);

const char *SSID = "SENAI EDUCACIONAL";
const char *SENHA = "info@134";

const char *BROKER = "98.87.147.56"; //? Servidor MQTT.
const int PORTA = 1883;
const char *TOPICO_SUB = "test/guilherme";
const char *TOPICO_PUB = "test/guilherme";

bool estadoLedEnviar = false;
int ultimoEstadoBotao = HIGH;

#define PINO_BOTAO 0

WiFiClient WIFIClient;         //? Instância um cliente para que outros objetos usem a conexão WiFi.
PubSubClient mqtt(WIFIClient); //? Intância um objeto para criar conexão com o broker.

void setup()
{
  Serial.begin(115200);
  Serial.println();

  Serial.printf("Conectando na rede: %s.", SSID);
  WiFi.begin(SSID, SENHA);

  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print("\n\r.");
    delay(500);
  }
  delay(1000);
  Serial.printf("\n\rConectado a rede: %s!\n\r", SSID);
  Serial.printf("\n\rConectado ao BROKER: %s!\n\r", BROKER);

  mqtt.setServer(BROKER, PORTA);
  mqtt.setCallback(aoReceber);

  String id = "esp32-" + String((uint32_t)ESP.getEfuseMac(), HEX);

  bool conectadoAoBroker = false;
  conectadoAoBroker = mqtt.connect(id.c_str());

  if (conectadoAoBroker)
  {
    Serial.printf("\n\rConectado ao BROKER: %s!\n\r", BROKER);
    mqtt.subscribe(TOPICO_SUB);
    Serial.printf("\n\rInscrito no tópico: %s!\n\r", TOPICO_SUB);
  }
  else
  {
    Serial.printf("\n\rFalha ao conectar ao BROKER: %s\n\r");
    Serial.printf("\n\rFalha:");
    Serial.print(mqtt.state());
  }
}

void loop()
{
   mqtt.loop();

  int leituraBotao = digitalRead(PINO_BOTAO);

  
  if (leituraBotao == LOW && ultimoEstadoBotao == HIGH) {
    estadoLedEnviar = !estadoLedEnviar; 

    
    JsonDocument doc;
    doc["estadoLed"] = estadoLedEnviar;

    String mensagem;
    serializeJson(doc, mensagem);

    
    mqtt.publish(TOPICO_PUB, mensagem.c_str());

    Serial.printf("Comando Enviado:");
    
    Serial.printf(estadoLedEnviar ? "LED: LIGADO" : "LED: DESLIGADO");

    }

  ultimoEstadoBotao = leituraBotao;
}


void aoReceber(char *topico, byte *payload, unsigned int tamanho)
{
  String mensagem;
  mensagem.reserve(tamanho); //? Evita realocações enquanto a string cresce.

  for (unsigned int i = 0; i < tamanho; i++)
  {
    mensagem += (char)payload[i];
  }

  Serial.printf("Mensagem recebida no tópico: %s! \n\r Mensagem:\n\r%s\n\n\r", topico, mensagem.c_str());

  tratarJson(mensagem);
}

void tratarJson(String mensagem)
{
  JsonDocument doc;

  DeserializationError codigoErro = deserializeJson(doc, mensagem);

  bool estadoLed = doc["estadoLed"].as<bool>();

  if (estadoLed)
  {
    Serial.println("LED LIGADO");
    rgbLedWrite(48, 255, 0, 0);
  }
  else
  {
    Serial.println("LED DESLIGADO");
    rgbLedWrite(48, 0, 0, 0);
  }
}