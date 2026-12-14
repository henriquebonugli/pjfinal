#include <Arduino.h>
#include <WiFi.h>
#include "internet.h"
#include "senha.h"

const unsigned long tempoConexao = 10000;
const unsigned long tempoReconexao = 5000;

unsigned long tempoUltimaConexao = 0;

void conexaoWiFi()
{
  Serial.printf("Conectando ao WIFI: %s", SSID);

  WiFi.begin(SSID, SENHA);

  unsigned long tempoWifi = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - tempoWifi < tempoConexao)
  {
    Serial.print(".");
    delay(500);
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWifi conectado com sucesso");
    Serial.print("Endereco IP: ");
    Serial.println(WiFi.localIP());
  }
  else {
    Serial.println("\nFalha ao se conectar");
  }
}

void reconexaoWiFi()
{
  unsigned long tempoAtual = millis();

  if (tempoAtual - tempoUltimaConexao > tempoReconexao) {

    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("Conexao Wifi perdida");
      conexaoWiFi();
    }

    tempoUltimaConexao = tempoAtual;
  }
}
