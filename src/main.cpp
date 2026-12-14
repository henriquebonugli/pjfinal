
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Keypad.h>
#include "internet.h"
#include "senha.h"

// ---------- MQTT ----------
const char mqtt_server[] = "broker.emqx.io";
const int mqtt_port = 1883;

const char *mqtt_client_id = "senai134_esp-henrique";

const char *mqtt_topic_sub = "senai134/canaldegente/pub";
const char *mqtt_topic_pub = "senai_PJfinal/pub";

// ---------- Teclado ----------
const byte LINHAS = 4;
const byte COLUNAS = 3;

char teclas[LINHAS][COLUNAS] =
{
  {'1', '2', '3'},
  {'4', '5', '6'},
  {'7', '8', '9'},
  {'*', '0', '#'}
};

byte pinosLinhas[LINHAS] = {26, 25, 33, 32};
byte pinosColunas[COLUNAS] = {18, 19, 27};

Keypad keypad = Keypad(
  makeKeymap(teclas),
  pinosLinhas,
  pinosColunas,
  LINHAS,
  COLUNAS
);

// ---------- Senha ----------
String senhaCorreta = "1111";
String senhaDigitada = "";

int tentativas = 0;
const int maxTentativas = 3;

// ---------- MQTT Client ----------
WiFiClient espClient;
PubSubClient Client(espClient);

// ---------- Protótipos ----------
void conectaMqtt();
void retornomqtt(char *topic, byte *payload, unsigned int length);
void publicaJson(const char *mensagem);

// ---------- Publica JSON ----------
void publicaJson(const char *mensagem)
{
  JsonDocument doc;

  doc["disp"] = "Esp-henrique";
  doc["msg"] = mensagem;

  String stringJson;

  serializeJson(doc, stringJson);

  if (Client.connected())
  {
    bool publicado = Client.publish(
      mqtt_topic_pub,
      stringJson.c_str()
    );

    if (publicado)
    {
      Serial.println("Publicado no MQTT:");
      Serial.println(stringJson);
    }
    else
    {
      Serial.println("Erro ao publicar no MQTT");
    }
  }
  else
  {
    Serial.println("MQTT desconectado");
  }
}

// ---------- Conecta MQTT ----------
void conectaMqtt()
{
  while (!Client.connected())
  {
    Serial.print("Conectando ao MQTT...");

    if (Client.connect(mqtt_client_id))
    {
      Serial.println("Conectado!");

      Client.subscribe(mqtt_topic_sub);
    }
    else
    {
      Serial.print("Falhou, rc=");
      Serial.println(Client.state());

      delay(5000);
    }
  }
}

// ---------- Recebe MQTT ----------
void retornomqtt(char *topic, byte *payload, unsigned int length)
{
  String mensagem = "";

  for (unsigned int i = 0; i < length; i++)
  {
    mensagem += (char)payload[i];
  }

  Serial.print("Recebido [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(mensagem);

  JsonDocument doc;

  DeserializationError erro = deserializeJson(doc, mensagem);

  if (!erro)
  {
    const char *disp = doc["disp"] | "desconhecido";
    const char *msg = doc["msg"] | "";

    Serial.print(disp);
    Serial.print(" disse: ");
    Serial.println(msg);
  }
}

// ---------- Setup ----------
void setup()
{
  Serial.begin(115200);
  Serial.setTimeout(5000);

  conexaoWiFi();

  Client.setServer(mqtt_server, mqtt_port);
  Client.setCallback(retornomqtt);

  conectaMqtt();

  Serial.println("Sistema de senha");
  Serial.println("Digite a senha e pressione #");
  Serial.println("Use * para apagar a senha");
}

// ---------- Loop ----------
void loop()
{
  reconexaoWiFi();

  if (!Client.connected())
  {
    conectaMqtt();
  }

  Client.loop();

  // ---------- Serial para MQTT ----------
  if (Serial.available() > 0)
  {
    String textoDigitado = Serial.readStringUntil('\n');
    textoDigitado.trim();

    if (textoDigitado.length() > 0)
    {
      publicaJson(textoDigitado.c_str());
    }
    else
    {
      Serial.println("Mensagem vazia");
    }
  }

  // ---------- Teclado ----------
  char tecla = keypad.getKey();

  if (tecla)
  {
    if (tecla == '*')
    {
      senhaDigitada = "";

      Serial.println();
      Serial.println("Senha apagada");
    }
    else if (tecla == '#')
    {
      Serial.println();

      if (senhaDigitada == senhaCorreta)
      {
        Serial.println("Senha correta!");
        Serial.println("Acesso liberado");

        publicaJson("Senha correta");

        tentativas = 0;
      }
      else
      {
        tentativas++;

        Serial.println("Senha incorreta!");
        Serial.print("Tentativas: ");
        Serial.println(tentativas);

        if (tentativas >= maxTentativas)
        {
          Serial.println("3 erros! Publicando no MQTT");

          publicaJson("Senha incorreta");

          tentativas = 0;
        }
      }

      senhaDigitada = "";
    }
    else
    {
      senhaDigitada += tecla;

      Serial.print("*");
    }
  }
}
