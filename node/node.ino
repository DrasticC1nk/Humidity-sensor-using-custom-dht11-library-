//INCLUDING THE DEPENDENCIES 
#include <ESP8266WiFi.h>
#include <Wire.h>
#include <PubSubClient.h> 

//DEFINING ALL THE VARIABLE WE NEED TO CONNCET OT THE WIFI AND MQTT
#define WLAN_SSID       "Anugrah"
#define WLAN_PASS       "12345678"
#define AIO_SERVER      "100.85.135.129"  
#define AIO_SERVERPORT  1883            

//EARLIER WE WERE USING SOME OTHER MQTT SERVICETHAT HAD MANDATORY AUTHENTICATION
/*#define AIO_USERNAME    ""              
#define AIO_KEY         ""*/              

//SETTING UP THE MQTT
WiFiClient espClient;
PubSubClient mqtt(espClient); 

//OUR FEEDS WITH TOPIC NAMES
#define TEMPERATURE_TOPIC    "home/temperature"  
#define HUMIDITY_TOPIC       "home/humidity"     

//SETTING UP THE I2C CONNECTION
//IN ARDUINO THESE PINS ARE SET AS A4 AND A5 RESPECTIVELY AND CAN'T BE CHNAGED 
#define SDA_PIN D2 //SERIAL DATA
#define SCL_PIN D1 //SERAIL CLOCK

//RUN ONCE ON STARTUP
void setup() 
{
  //SETTING THE BAUDRATE
  Serial.begin(9600);
  delay(10);

  //SETTING UP THE I2C
  Wire.begin(SDA_PIN, SCL_PIN);

  //FOR DEBUGGING
  Serial.println("Connecting to WiFi...");

  //SETTIG UP THE WIFI
  WiFi.begin(WLAN_SSID, WLAN_PASS);

  //CONNECTING TO WIFI
  while(WiFi.status() != WL_CONNECTED) 
  {
    delay(500);

    Serial.print(".");
  }

  //MORE DEBUGGING 
  Serial.println("\nWiFi connected!");
  Serial.print("IP address: "); Serial.println(WiFi.localIP());

  //CONNECTING TO MQTT
  mqtt.setServer(AIO_SERVER, AIO_SERVERPORT); 
  mqtt.setCallback(mqttCallback); //FOR INCOMMING MESSAGES 

  MQTT_connect(); 
}

void loop() 
{
  //FAILSAFE TO MAINTAIN MQTT CONNECTION
  MQTT_connect();

  //REQUESTING ARDUINO'S DATA(20 BYTES)
  Wire.requestFrom(1, 20); 

  String data = "";

  //PACKING THE DATA WE RECIEVED AND PRINTING IT IN THE SERIAL MONITOR
  while(Wire.available()) 
  {
    char c = Wire.read();

    if(isPrintable(c)) 
    {
      data += c;
    }
  }

  Serial.println("Received from Arduino: " + data);

  //PUBLISHING TO THE BROKER
  float temp = 0.0, hum = 0.0;

  if (sscanf(data.c_str(), "T:%f H:%f", &temp, &hum) == 2) 
  {
    char tempString[8];

    dtostrf(temp, 1, 2, tempString);  

    if(mqtt.publish(TEMPERATURE_TOPIC, tempString)) 
    {
      Serial.println("Temperature sent!");
    } 
    else 
    {
      Serial.println("Failed to send temperature");
    }

    char humString[8];

    dtostrf(hum, 1, 2, humString); 

    if(mqtt.publish(HUMIDITY_TOPIC, humString)) 
    {
      Serial.println("Humidity sent!");
    } 
    else 
    {
      Serial.println("Failed to send humidity");
    }
  } 
  else 
  {
    Serial.println("Error parsing data.");
  }

  delay(5000); 
}

//HELPER FUNCTION TO CONNCET TO MQTT
void MQTT_connect() 
{
  if(mqtt.connected()) 
  {
    return; 
  }

  Serial.print("Connecting to MQTT... ");
  
  while(!mqtt.connected())
  {
    String clientId = "ESP8266Client-";

    clientId += String(WiFi.macAddress()); 

    if(mqtt.connect(clientId.c_str())) 
    {
      Serial.println("MQTT Connected!");

      mqtt.subscribe(TEMPERATURE_TOPIC);  
      mqtt.subscribe(HUMIDITY_TOPIC);     
    } 
    else 
    {
      Serial.print("Failed to connect, rc=");
      Serial.print(mqtt.state());

      Serial.println(" Retrying...");
      delay(5000); 
    }
  }
}

//HELPER FUNCTION TO HANDLE INCOMING MESSAGES
void mqttCallback(char* topic, byte* payload, unsigned int length) 
{
  Serial.print("Message received on topic: ");
  Serial.print(topic);
  Serial.print(". Message: ");

  for(int i = 0; i < length; i++) 
  {
    Serial.print((char)payload[i]);
  }
  
  Serial.println();
}
