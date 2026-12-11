// lien vers le site web http://192.168.15.178:80

//---------------------------------------------------------------------------------------------------Inclusion des biblioteques

#include <SPI.h>
#include <Ethernet2.h>
#include <SD.h>
#define REQ_BUF_SZ   60          // taille du buffer pour stocker les requettes http

//---------------------------------------------------------------------------------------------------Parametres IP du Serveur

byte mac[] = {0xA8, 0x61, 0x01, 0xAE, 0x79, 0xEA};
IPAddress ip(192, 168, 15, 178);
EthernetServer server(80);

//---------------------------------------------------------------------------------------------------Variables globales

File webFile;

char HTTP_req[REQ_BUF_SZ] = {0}; // requête HTTP stockée en chaine de caractere terminée par null
char req_index = 0;              // indexation à 0 dans le buffer

boolean LED_state[4] = {0};       // stores the states of the LEDs

//---------------------------------------------------------------------------------------------------SETUP

void setup()
{
  pinMode(10, OUTPUT);    // Pin SS (Slave Select) Actif à l'état bas (généré par le maître)
  digitalWrite(10, HIGH);   // Nb: voir le protocole SPI

  Ethernet.begin(mac, ip);    // Initialisation du serveur WEB
  server.begin();             // Debut d'écoute des clients
  Serial.begin(9600);         // Pour le debogage

  //---------------------------------------------------------------------------------------------------Initialisation et test de lecture de la carte SD

  Serial.println("Initializing SD card...");
  if (!SD.begin(4)) {
    Serial.println("ERROR - SD card initialization failed!");
    return;    // init failed
  }
  Serial.println("SUCCESS - SD card initialized.");

  if (!SD.exists("index.htm")) {
    Serial.println("ERROR - Can't find index.htm file!");
    return;  // can't find index file
  }
  Serial.println("SUCCESS - Found index.htm file.");

  //---------------------------------------------------------------------------------------------------Initialisation des BP et LEDs

  pinMode(7, INPUT);
  pinMode(8, INPUT);
  pinMode(9, INPUT);
  // LEDs
  pinMode(2, OUTPUT);
  pinMode(3, OUTPUT);
  pinMode(5, OUTPUT);
  pinMode(6, OUTPUT);

}

//---------------------------------------------------------------------------------------------------LOOP

void loop()
{
  //---------------------------------------------------------------------------------------------------Connexion et test client

  EthernetClient client = server.available();     // Connexion avec client

  if (client) {
    boolean currentLineIsBlank = true;
    while (client.connected()) {                // Client connecté
      if (client.available()) {                 // Client pret pour lecture
        char c = client.read();                 // Lire 1 octet du client répondre au client uniquement après la dernière ligne reçue

        if (req_index < (REQ_BUF_SZ - 1)) {     // Mettre en tampon la 1ere partie de la requête HTTP dans le tableau HTTP_req laisser le dernier élément du tableau à 0 pour mettre fin à la chaîne de fin (REQ_BUF_SZ - 1)
          HTTP_req[req_index] = c;              // save HTTP request character
          req_index++;
        }

        if (c == '\n' && currentLineIsBlank) {              // La dernière ligne de la demande client est vide et se termine par \n répondre au client
          client.println("HTTP/1.1 200 OK");

          if (StrContains(HTTP_req, "ajax_inputs")) {
            client.println("Content-Type: text/xml");
            client.println("Connection: keep-alive");
            client.println();
            
            SetLEDs();                                      // Appel fonction
            XML_response(client);                           // Appel fonction
          }
          
          else {

            client.println("Content-Type: text/html");
            client.println("Connection: keep-alive");
            client.println();
  
//--------------------------------------------------------------------------------------------------- Envoie du site web au client (de la carte SD au navigateur)

            if (StrContains(HTTP_req, "GET / ") || StrContains(HTTP_req, "GET /index.htm")) {
              webFile = SD.open("index.htm");                     // Ouverture de la page WEB
            }
            else if (StrContains(HTTP_req, "GET /ihm.htm")) {
              webFile = SD.open("ihm.htm");                       // Ouverture de la page WEB
            }

            if (webFile) {
              while (webFile.available()) {
                client.write(webFile.read());     // Envoie de la page au client
              }
              webFile.close();
            }
          }
          
          Serial.print(HTTP_req);           // display received HTTP request on serial port
          req_index = 0;                              // MAZ du tampon et tous les éléments du tampon
          StrClear(HTTP_req, REQ_BUF_SZ);             // MAZ du tampon et tous les éléments du tampon
          break;
        }
        
        if (c == '\n') {
          currentLineIsBlank = true;                // Commence une nouvelle ligne avec le caractère suivant \n recu
        }
        else if (c != '\r') {
          currentLineIsBlank = false;               // Pas de nouvelle ligne si \r recu
        }
      }     // end if (client.available())
    }     // end while (client.connected())
    delay(1);         // Pour pas que le navigateur sature
    client.stop();    // Fin de connexion
  }    // end if (client)
}

//--------------------------------------------------------------------------------------------------- Fonction LEDs

void SetLEDs(void)
{
  // LED 1 (pin 2)
  if (StrContains(HTTP_req, "LED1=1")) {
    LED_state[0] = 1;  // save LED state
    digitalWrite(2, HIGH);
  }
  else if (StrContains(HTTP_req, "LED1=0")) {
    LED_state[0] = 0;  // save LED state
    digitalWrite(2, LOW);
  }
  // LED 2 (pin 3)
  if (StrContains(HTTP_req, "LED2=1")) {
    LED_state[1] = 1;  // save LED state
    digitalWrite(3, HIGH);
  }
  else if (StrContains(HTTP_req, "LED2=0")) {
    LED_state[1] = 0;  // save LED state
    digitalWrite(3, LOW);
  }
  // LED 3 (pin 5)
  if (StrContains(HTTP_req, "LED3=1")) {
    LED_state[2] = 1;  // save LED state
    digitalWrite(5, HIGH);
  }
  else if (StrContains(HTTP_req, "LED3=0")) {
    LED_state[2] = 0;  // save LED state
    digitalWrite(5, LOW);
  }
  // LED 4 (pin 6)
  if (StrContains(HTTP_req, "LED4=1")) {
    LED_state[3] = 1;  // save LED state
    digitalWrite(6, HIGH);
  }
  else if (StrContains(HTTP_req, "LED4=0")) {
    LED_state[3] = 0;  // save LED state
    digitalWrite(6, LOW);
  }
}

//--------------------------------------------------------------------------------------------------- Fonction XML
// Envoie les valeurs stocker dans les variables XML

void XML_response(EthernetClient cl)
{
  int analog_val;            // stores value read from analog inputs
  int count;                 // used by 'for' loops
  int sw_arr[] = {7, 8, 9};  // pins interfaced to switches

  cl.print("<?xml version = \"1.0\" ?>");
  cl.print("<inputs>");
  // read analog inputs
  analog_val = analogRead(A0)
  cl.print("<analog>");
  cl.print(analog_val);
  cl.println("</analog>");
  
  // read switches
  for (count = 0; count < 3; count++) {
    cl.print("<switch>");
    if (digitalRead(sw_arr[count])) {
      cl.print("ON");
    }
    else {
      cl.print("OFF");
    }
    cl.println("</switch>");
  }
  // checkbox LED states
  // LED1
  cl.print("<LED>");
  if (LED_state[0]) {
    cl.print("checked");
  }
  else {
    cl.print("unchecked");
  }
  cl.println("</LED>");
  // LED2
  cl.print("<LED>");
  if (LED_state[1]) {
    cl.print("checked");
  }
  else {
    cl.print("unchecked");
  }
  cl.println("</LED>");
  // button LED states
  // LED3
  cl.print("<LED>");
  if (LED_state[2]) {
    cl.print("on");
  }
  else {
    cl.print("off");
  }
  cl.println("</LED>");
  // LED4
  cl.print("<LED>");
  if (LED_state[3]) {
    cl.print("on");
  }
  else {
    cl.print("off");
  }
  cl.println("</LED>");

  cl.print("</inputs>");
}


//--------------------------------------------------------------------------------------------------- Fonction StrClear

void StrClear(char *str, char length)
{
  for (int i = 0; i < length; i++) {
    str[i] = 0;
  }
}

//--------------------------------------------------------------------------------------------------- Parseur StrContains

//Le parseur recherche sfind dans le string str et renvoie
//- 1 si sfind trouvée
//- 0 si la sfind n'est pas trouvée

char StrContains(char *str, char *sfind)
{
  char found = 0;
  char index = 0;
  char len;

  len = strlen(str);

  if (strlen(sfind) > len) {
    return 0;
  }
  while (index < len) {
    if (str[index] == sfind[found]) {
      found++;
      if (strlen(sfind) == found) {
        return 1;
      }
    }
    else {
      found = 0;
    }
    index++;
  }

  return 0;
}
