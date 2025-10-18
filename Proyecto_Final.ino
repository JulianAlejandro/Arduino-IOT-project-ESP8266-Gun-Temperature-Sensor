

#include <String>
#include <iostream>
#include "Servidor.hpp"
#include "MemoriaFlash.hpp""

//-----------------SENSOR TEMPERATURA--------------------------------
#include <Wire.h>
#include <Adafruit_MLX90614.h>
//----------------------------------------------------------------------
Adafruit_MLX90614 mlx = Adafruit_MLX90614();

//varialbles para saber en que modo esta
int MODO=0;
int MODO_ANTERIOR=0;

//variables que se mostraran por la interfaz
int bateria=6;
int registros =0 ;
float temperatura=0;

//variables que se actualizara con la interfaz de usuario cada vez que se introduzcan
int umbral=100;
String nombreMedidor;
String telefonoMedidor;
String nombre ;
String apellido ;
String telefono ;
String direccion;

//variables usadas para gestionar el bucle de la medida periodica con millis()
unsigned long tiempo = 0;
unsigned long tiempo_1s = 0;

//variable usada para el toogle de los leds RGB
int toogle=1;

//variables que almacenan los valoresde necesarios para obtener la distancia
long t; 
long d;



void setup() {
  
  //iniciamos el serial para depurar
     Serial.begin(115200);
//--------------sensor e distancia-------------------
     pinMode(D5,OUTPUT);//trigger
     pinMode(D0,INPUT);//ECHO
     digitalWrite(D5,LOW);
//--------------Entradas analogicas------------------
     pinMode(AnalogicoBateria,INPUT);
 //-------------led RGB------------------------------
     pinMode(D8,OUTPUT);//LED ROJO
     pinMode(D7,OUTPUT);//LED VERDE
     pinMode(D3,OUTPUT);//LED AZUL
//--------------Inicializacion del server -----------
      initServer();//conexion con red wiffi 
      initSPIFFS();//memoria Flash
//-----------sensor temperatura----------------------
       mlx.begin(); 
    

    
    server.on("/",[](){
      instalacion();
      direccion = server.arg("direccion");
      nombreMedidor = server.arg("medidor");
      telefonoMedidor = server.arg("telefonoMedidor");
    });
    
    server.on("/manual",manual);

    server.on("/mostrar",mostrar);

    server.on("/formulario",[](){ 
      formulario();    
      nombre = server.arg("nombre");
      apellido = server.arg("apellido");
      telefono =server.arg("telefono");       
    });

    server.on("/automatico",[](){
       automatico();     
       umbral = server.arg("nombre").toFloat();     
    });

     server.on("/visualizar",visualizar);

     server.on("/borrarFlash",borrar);
}

void loop() {
 server.handleClient();   
 
 switch(MODO){  
   case INSTALACION:
     Serial.print("el modo es instalacion");
     //obtencion de el valor de la bateria
     bateria = analogRead(AnalogicoBateria);
     bateria = bateria*100/931;
     //color morado
       digitalWrite(D8,HIGH);
       digitalWrite(D7,LOW);
       digitalWrite(D3,HIGH);
       
      MODO_ANTERIOR = INSTALACION;
      MODO=30;//ESTA SENTENCIA SOLO SIRVE PARA SALIR DEL MODO, QUE SOLO SE EJECUTE 1 VEZ
   break;
 
  case MANUAL:
         Serial.print("el modo es MANUAL");
        //obtencion del valor de la bateria
         bateria = analogRead(AnalogicoBateria);
         bateria = bateria*100/931;
      if(MODO_ANTERIOR == INSTALACION){
        digitalWrite(D8,LOW);//En el modo manual es necesario tener los leds apagados 
        digitalWrite(D7,LOW);
        digitalWrite(D3,LOW);       
        }
      if(MODO_ANTERIOR==FORMULARIO){//si se vuelve a manual desde forumalario, es porque el formulario se ha terminado y se pueden capturar los valores      
          timeClient.update(); //sincronizamos con el server NTP
          Serial.println(timeClient.getFormattedDate());
               //----------------------------------AQUI SE GUARDA-----------------------------------------------------
              File Fichero;
               Fichero = SPIFFS.open("/registros.txt", "a");
                  if (!Fichero) {Serial.println("Fallo apertura de archivo para escritura");}

                  Fichero.print("Fecha: ");
                  Fichero.print(timeClient.getFormattedDate());
                  Fichero.print("->|Medida de temperatura MANUAL:   TEMPERATURA: ");
                  Fichero.print(temperatura);
                  Fichero.print("  |Nombre:  ");
                  Fichero.print(nombre);
                  Fichero.print("  |Apellido:  ");
                  Fichero.print(apellido);
                  Fichero.print("  |Telefono:  ");
                  Fichero.println(telefono);
                  Fichero.close();
                  registros++;
    }
   MODO_ANTERIOR=MANUAL;
   MODO=30;//esta sentencia provoca que esto se ejecute solo 1 vez 
  break;

  case MEDIDA:
     Serial.print("el modo es MEDIDA");
     //obtencion del valor de la bateria
     bateria = analogRead(AnalogicoBateria);
     bateria = bateria*100/931;

 //flash que indica que se ha tomado la medida 
      digitalWrite(D8,HIGH);
      digitalWrite(D7,HIGH);
      digitalWrite(D3,HIGH);
      delay(100);
      digitalWrite(D8,LOW);
      digitalWrite(D7,LOW);
      digitalWrite(D3,LOW);

      MODO_ANTERIOR = MEDIDA;
      MODO=30;
   break;

   case FORMULARIO:
     Serial.print("el modo es FORMULARIO");
     //medida del nivel de bateria
     bateria = analogRead(AnalogicoBateria);
     bateria = bateria*100/1024;
     MODO_ANTERIOR = FORMULARIO;
     MODO=30;
   break;
  
  
  case AUTOMATICO:
    //Este modo se va a ejecutar periodicamente
      = tiempomillis();
     if(tiempo >= (tiempo_1s + 1000)){
      tiempo_1s = tiempo;
      //esto se repite cada  1 segundo siempre que nos encontremos en el estado de AUTOMATICO
        obtener_distancia();
         if(d>0 & d<11){
            temperatura = mlx.readObjectTempC();
            if(temperatura > umbral && umbral > 0){
              Serial.print("AHORA SE GUARDA EL VALOR DE LA  TEMPERATURA y cro que la posicicon del que esta siendo medido: ");
              Serial.println(temperatura);
               timeClient.update(); //sincronizamos con el server NTP
               Serial.println(timeClient.getFormattedDate());
               //-----------------------AQUI SE GUARDA----------------------------------------------------
                       File Fichero;
                       Fichero = SPIFFS.open("/registros.txt", "a");
                  if (!Fichero) {
                          Serial.println("Fallo apertura de archivo para escritura");
                   }
                  Fichero.print("Fecha: ");
                  Fichero.print(timeClient.getFormattedDate());
                  Fichero.print("->|Medida de temperatura AUTOMATICO   TEMPERATURA: ");
                  Fichero.print(temperatura);
                  Fichero.print(" |UMBRAL:  ");
                  Fichero.print(umbral);
                  Fichero.print(" |Direccion Medidor:  ");
                  Fichero.println(direccion);
   
                   Fichero.close();
                   registros++;
               //-----------------------------------------------------------------------------------------
                  //en este caso los leds lucen azul indicando que se estan guardando las medidas mayores a umbral
                   if(toogle==1){
                     digitalWrite(D8,LOW);
                     digitalWrite(D7,LOW);
                     digitalWrite(D3,HIGH); 
                      toogle=!toogle;
                    }else{
                      digitalWrite(D8,LOW);
                      digitalWrite(D7,LOW);
                      digitalWrite(D3,LOW);
                      toogle=!toogle;
                    }
              }else{
                 //en este caso los leds lucen de verde indicando que no se sobrepaso el nivel umbral
                 if(toogle==1){
                 digitalWrite(D3,LOW);
                 digitalWrite(D7,HIGH);
                 digitalWrite(D8,LOW);
                 toogle=!toogle;
                 }else{
                 digitalWrite(D3,LOW);
                 digitalWrite(D7,LOW);
                 digitalWrite(D8,LOW);
                 toogle=!toogle;
                 }
               }//
            }else{
                 //en este caso los leds lucen rojo indicando que la distancia es demasiado lejana para medir
                if(toogle==1){
                digitalWrite(D8,HIGH);
                digitalWrite(D7,LOW);
                digitalWrite(D3,LOW);
                toogle=!toogle;
                }else{
                digitalWrite(D8,LOW);
                digitalWrite(D7,LOW);
                digitalWrite(D3,LOW);                   
                toogle=!toogle;
                }
              
             }
      }
  break;
  
  case VISUALIZAR:
   Serial.print("el modo es VISUALIZACION");
   //medida del valor de la bateria
    bateria = analogRead(AnalogicoBateria);
    bateria = bateria*100/931;
       MODO=30;
   break;
  
  case BORRAR:
     Serial.print("el modo es BORRARFLSH");
    //medida del valor de la bateria
     bateria = analogRead(AnalogicoBateria);
     bateria = bateria*100/1024;
     //se encienden el led color blanco
     digitalWrite(D3,HIGH);
     digitalWrite(D7,HIGH);
     digitalWrite(D8,HIGH);
     //se inicializan los registros
     registros = 0;
     MODO=30;
  break;
  
  default:
  break;
  
  }
  
  
}

  
void instalacion() {
     MODO = INSTALACION;
     File f = SPIFFS.open("/instalacion.html", "r");
     if(!f){Serial.println("no");}
     String data = f.readString();
     int tamano = data.length()+1;
     char arrayDataVariable[tamano];
     char ArrayData[tamano];
     data.toCharArray(ArrayData,tamano);
     sprintf(arrayDataVariable,ArrayData,bateria);
     server.send(200,"text/html",arrayDataVariable);
     f.close();    
}


void manual() {
    MODO = MANUAL;
    File f = SPIFFS.open("/manual.html", "r");
    if(!f){Serial.println("no");}
    String data = f.readString();
    int tamano = data.length()+1;
    char arrayDataVariable[tamano];
    char ArrayData[tamano];
    data.toCharArray(ArrayData,tamano);
    sprintf(arrayDataVariable,ArrayData,bateria,registros);
    server.send(200,"text/html",arrayDataVariable);
    f.close();    
}

void mostrar(){
    MODO=MEDIDA;
    temperatura = mlx.readAmbientTempC();
    Serial.print("EL VALOR DE LA TEMPERTAURA ES: ");
    Serial.print(temperatura);
    File f = SPIFFS.open("/mostrar.html", "r");
    if(!f){Serial.println("no");}
    String data = f.readString();    
    int tamano = data.length()+1;
    char arrayDataVariable[tamano];
    char ArrayData[tamano];
    data.toCharArray(ArrayData,tamano);
    sprintf(arrayDataVariable,ArrayData,bateria,temperatura);
    server.send(200,"text/html",arrayDataVariable);
    f.close();    
  
  }

void formulario() {
    MODO=FORMULARIO;
    File f = SPIFFS.open("/formulario.html", "r");
    if(!f){Serial.println("no");}
    String data = f.readString();
    int tamano = data.length()+1;
    char arrayDataVariable[tamano];
    char ArrayData[tamano];
    data.toCharArray(ArrayData,tamano);
    sprintf(arrayDataVariable,ArrayData,bateria,temperatura);
    server.send(200,"text/html",arrayDataVariable);
    f.close();    
}

void automatico() {
    MODO=AUTOMATICO;  
    File f = SPIFFS.open("/automatico.html", "r");
    if(!f){Serial.println("no");}
    String data = f.readString();
    int tamano = data.length()+1;
    char arrayDataVariable[tamano];
    char ArrayData[tamano];
    data.toCharArray(ArrayData,tamano);
    sprintf(arrayDataVariable,ArrayData,bateria,registros,umbral);
    server.send(200,"text/html",arrayDataVariable);
    f.close();    
}

void visualizar() {
   MODO = VISUALIZAR;
   File file = SPIFFS.open("/registros.txt","r");
   server.streamFile(file,"text/htm");
   file.close();
 
    /*
   //-----------------obtenemos de memoria los datos almacenados
   
              
              File Fich = SPIFFS.open("/registros.txt", "r");
                  if (!Fich) {
                          Serial.println("Fallo apertura de archivo para escritura");
                   }
              String registrados = Fich.readString();
                   Fich.close();

                   Serial.println(registrados);
   //------------------------------------------------------------
//%d</p>"

   */
  /* 
    File f = SPIFFS.open("/visualizar.html", "r");
    if(!f){Serial.println("no");}
    String data = f.readString();
    data = data + registrados;
     int tamano = data.length()+1;
    char arrayDataVariable[tamano];
    char ArrayData[tamano];
    data.toCharArray(ArrayData,tamano);
    
   // Serial.print(ArrayData);
 sprintf(arrayDataVariable,ArrayData,bateria,registros);

    server.send(200,"text/html",arrayDataVariable);
    
    //Serial.print(data);
   // server.send(200,"text/html",data);
    f.close();    
*/
}

void borrar() {
     MODO=BORRAR;
     borrar_registros();  
     File f = SPIFFS.open("/borrado.html", "r");
     if(!f){Serial.println("no");}
     String data = f.readString();
     int tamano = data.length()+1;
     char arrayDataVariable[tamano];
     char ArrayData[tamano];
     data.toCharArray(ArrayData,tamano);
     sprintf(arrayDataVariable,ArrayData,bateria);
     server.send(200,"text/html",arrayDataVariable); 
     f.close();    
}

void borrar_registros(){
           File Fichero;
           Fichero = SPIFFS.open("/registros.txt", "w");
           if (!Fichero) {
              Serial.println("Fallo apertura de archivo para escritura");
           }                 
           Fichero.close();
  }


void obtener_distancia(){
        digitalWrite(D5, HIGH);//TRIGER
        delayMicroseconds(10);          //Enviamos un pulso de 10us
        digitalWrite(D5, LOW);
        t = pulseIn(D0, HIGH); //obtenemos el ancho del pulso
        d = t/59;             //escalamos el tiempo a una distancia en cm
        Serial.print("Distancia: ");
        Serial.print(d);      //Enviamos serialmente el valor de la distancia
        Serial.print("cm");
        Serial.println();
  }
