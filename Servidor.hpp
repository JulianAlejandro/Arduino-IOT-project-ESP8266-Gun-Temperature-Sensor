#include "NTPClient.h"
#include <ESP8266WiFi.h>
#include <WiFiClient.h>
#include <WiFiUdp.h>
#include <ESP8266WebServer.h>
#include "Hardware.h"
//#include "Proyecto_Final"

ESP8266WebServer server(80);
/*
const char* ssid     = "DIGIFIBRA-DCXX";
const char* password = "3Z6b7TuyFX";
*/
/*
const char *ssid = "MIWIFI_2G_jKwa";
const char *password = "3akbr34w6fxa";
*/

const char *ssid = "julianwiffi";
const char *password = "12345678";


WiFiUDP ntpUDP;
//NTPClient timeClient(ntpUDP, "hora.rediris.es");
//NTPClient timeClient(ntpUDP, "hora.roa.es");
 NTPClient timeClient(ntpUDP, "hora.cica.es",+3600);

void instalacion();
void manual();
void exito();
void automatico();
void visualizar();
void borrar();
void handleNotFound();

IPAddress ip(192,168,43,38);
IPAddress gateway(192,168,43,38);
IPAddress subnet(255,255,255,0);

void initServer(){
// put your setup code here, to run once:

   WiFi.mode(WIFI_STA);
   WiFi.config(ip,gateway,subnet);
    WiFi.begin(ssid, password);
   // pinMode(5, OUTPUT);
   

    WiFi.begin(ssid, password);
    Serial.print("Conectando a:\t");
    Serial.println(ssid);
    
    // Esperar a que nos conectemos
    while (WiFi.status() != WL_CONNECTED){
      Serial.print('.');
      delay(1000);
    }

    timeClient.begin();//iniciamos tambien para obtener al hora y la fecha
    
    Serial.print("\n Conectando a:\t");
    Serial.println(WiFi.SSID()); 
    Serial.print("IP address:\t");
    Serial.println(WiFi.localIP());

                  
  //server.onNotFound(handleNotFound);        // When a client requests an unknown URI (i.e. something other than "/"), call function "handleNotFound"

  server.begin();                           // Actually start the server
  Serial.println("HTTP server started");
  Serial.print("IP address:\t");
  Serial.println(WiFi.localIP());
  SPIFFS.begin();

 // File f = SPIFFS.open("/medidas.txt", "w");
 // f.close();



 

  }






void handleNotFound() {

  String message = "File Not Found\n\n";
  message += "URI: ";
  message += server.uri();
  message += "\nMethod: ";
  message += ( server.method() == HTTP_GET ) ? "GET" : "POST";
  message += "\nArguments: ";
  message += server.args();
  message += "\n";

  for ( uint8_t i = 0; i < server.args(); i++ ) {
    message += " " + server.argName ( i ) + ": " + server.arg ( i ) + "\n";
  }

  server.send ( 404, "text/plain", message );
}
