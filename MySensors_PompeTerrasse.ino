#include <dataaverage.h>

#include <dht.h>

// Enable debug prints to serial monitor
//#define MY_DEBUG
#define CUVE_BLEUE

#if defined(CUVE_BLEUE)
#define MY_NODE_ID 4
String chainePresentation = "Shaton Cuve bleue";
#elif defined(CUVE_VERTE)
#define MY_NODE_ID 5
String chainePresentation = "Shaton Cuve verte";
#else
Erreur
#endif
#define MY_REPEATER_FEATURE

#include <MyConfigFlea.h>
#include <MyConfig.h>
#include <MySensors.h>
#include <DallasTemperature.h>
#include <OneWire.h>


#if defined(CUVE_BLEUE)
static const uint8_t ds18b20Pin = A2;
OneWire oneWire(ds18b20Pin); // Setup a oneWire instance to communicate with any OneWire devices (not just Maxim/Dallas temperature ICs)
DallasTemperature dsTemp(&oneWire); // Pass the oneWire reference to Dallas Temperature.
// to hold device address
DeviceAddress exterieurTemperature;
DeviceAddress pompeTemperature;
DeviceAddress bassinTemperature;
uint8_t numberOfTemp = 0;
#endif

enum
{
    pinPompe = 6,
    PIN_CUVE_HAUT = 2,
    PIN_CUVE_BAS = 3,
};


#if defined(CUVE_BLEUE)
void printAdresse(DeviceAddress& adresse)
{
    for (uint8_t i = 0; i < 8; i++)
    {
        Serial.print("0x");
        if (adresse[i] < 0x10) Serial.print("0");
        Serial.print(adresse[i], HEX);
        if (i < 7) Serial.print(", ");
    }
}
#endif

bool cuvePrincipalePleine = false;

void before()
{
    cuvePrincipalePleine = false;
#if defined(CUVE_BLEUE)
    // Startup up the OneWire library
    dsTemp.begin();
    dsTemp.setResolution(12);
    numberOfTemp = dsTemp.getDeviceCount();
    if (numberOfTemp > 0)
    {
        for (int i = 0; i < numberOfTemp; i++)
        {
            DeviceAddress adresse;
            if (!dsTemp.getAddress(adresse, i))
            {
                Serial.print("Unable to find address for DS18B20 #");
                Serial.println(i);
            }
            else
            {
                Serial.print("Adresse du DS18B20 #");
                Serial.print(i);
                Serial.print(" = ");
                printAdresse(adresse);
                Serial.println("");
            }
        }
    }
    else
    {
        Serial.println("Pas de DS18B20");
    }
    // Température Exterieur
    exterieurTemperature[0] = 0x28;
    exterieurTemperature[1] = 0xFF;
    exterieurTemperature[2] = 0xB0;
    exterieurTemperature[3] = 0xf2;
    exterieurTemperature[4] = 0x92;
    exterieurTemperature[5] = 0x16;
    exterieurTemperature[6] = 0x05;
    exterieurTemperature[7] = 0x6f;
    // Température pompe
    pompeTemperature[0] = 0x28;
    pompeTemperature[1] = 0xFF;
    pompeTemperature[2] = 0xE7;
    pompeTemperature[3] = 0x52;
    pompeTemperature[4] = 0xC0;
    pompeTemperature[5] = 0x17;
    pompeTemperature[6] = 0x05;
    pompeTemperature[7] = 0xF2;
    // Température bassin
    bassinTemperature[0] = 0x28;
    bassinTemperature[1] = 0xFF;
    bassinTemperature[2] = 0x7C;
    bassinTemperature[3] = 0x05;
    bassinTemperature[4] = 0xB3;
    bassinTemperature[5] = 0x17;
    bassinTemperature[6] = 0x01;
    bassinTemperature[7] = 0x01;
#endif
//    // On force les 3 températures
//    numberOfTemp = 1;
    // On éteint la pompe
    pinMode(pinPompe, OUTPUT);
    digitalWrite(pinPompe, LOW);
}

enum {
    CHILD_ID_TEMP_EXTERIEUR,
    CHILD_ID_TEMP_POMPE,
    CHILD_ID_TEMP_BASSIN,
    CHILD_ID_CUVE_HAUT,
    CHILD_ID_CUVE_BAS,
    CHILD_ID_POMPE,
    CHILD_ID_CUVE_PRINCIPALE_PLEINE
};

static const long cycleMs = 2500;
static const uint8_t cycleCountSize = 6 * (60000 / cycleMs);

#if defined(CUVE_BLEUE)
MyMessage temperatureExterieurMsg(CHILD_ID_TEMP_EXTERIEUR, V_TEMP);
MyMessage temperaturePompeBleueMsg(CHILD_ID_TEMP_POMPE, V_TEMP);
MyMessage temperatureBassinMsg(CHILD_ID_TEMP_BASSIN, V_TEMP);
DataAverage temperatureExterieurAverage(cycleCountSize);
DataAverage temperaturePompeAverage(cycleCountSize);
DataAverage temperatureBassinAverage(cycleCountSize);
#endif
MyMessage cuveHautMsg(CHILD_ID_CUVE_HAUT, V_STATUS);
MyMessage cuveBasMsg(CHILD_ID_CUVE_BAS, V_STATUS);
MyMessage pompeMsg(CHILD_ID_POMPE, V_STATUS);
MyMessage cuvePrincipalePleineMsg(CHILD_ID_CUVE_PRINCIPALE_PLEINE, V_STATUS);


void presentation()
{
    Serial.println(chainePresentation);
    // Send the sketch version information to the gateway and Controller
    sendSketchInfo(chainePresentation.c_str(), "1.0");

    // Register all sensors to gateway (they will be created as child devices)
#if defined(CUVE_BLEUE)
    present(CHILD_ID_TEMP_EXTERIEUR, S_TEMP, "Extérieur");
    present(CHILD_ID_TEMP_POMPE, S_TEMP, "Pompe");
    present(CHILD_ID_TEMP_BASSIN, S_TEMP, "Bassin");
    float temperatureExterieur;
    if (processTemperature(temperatureExterieur, exterieurTemperature, temperatureExterieurAverage))
    {
        send(temperatureExterieurMsg.set(temperatureExterieur, 1));
    }

    float temperaturePompe;
    if (processTemperature(temperaturePompe, pompeTemperature, temperaturePompeAverage))
    {
        send(temperaturePompeBleueMsg.set(temperaturePompe, 1));
    }

    float temperatureBassin;
    if (processTemperature(temperatureBassin, bassinTemperature, temperatureBassinAverage))
    {
        send(temperatureBassinMsg.set(temperatureBassin, 1));
    }
#endif
    present(CHILD_ID_POMPE, S_BINARY, "Pompe");
    present(CHILD_ID_CUVE_HAUT, S_BINARY, "Plein cuv");
    present(CHILD_ID_CUVE_BAS, S_BINARY, "Vide cuve");
    present(CHILD_ID_CUVE_PRINCIPALE_PLEINE, S_BINARY, "Plein cuve Principale");
}

void setup()
{
#if defined(CUVE_BLEUE)
    if (numberOfTemp > 0)
    {
        dsTemp.begin();
        // requestTemperatures() will not block current thread
        dsTemp.setWaitForConversion(false);
    }
#endif
    //    // Capteurs de hauteur d'eau
    // Il faut des pulldown externes
    //    pinMode(PIN_CUVE_BLEUE_HAUT, INPUT_PULLUP);
    //    pinMode(PIN_CUVE_BLEUE_BAS, INPUT_PULLUP);
    //    pinMode(PIN_CUVE_VERTE_HAUT, INPUT_PULLUP);
    //    pinMode(PIN_CUVE_VERTE_BAS, INPUT_PULLUP);

}

#if defined(CUVE_BLEUE)
bool processTemperature(float& temperature, const DeviceAddress& device, DataAverage& dataAverage)
{
    bool retour = true;
    temperature = dsTemp.getTempC(device);
    if (!isnan(temperature) && (temperature > -127.0) && (temperature < 80.0))
    {
        dataAverage.addSample(temperature);

        Serial.print("T : ");
        Serial.println(temperature);
    }
    else
    {
        Serial.print("Erreur T : ");
        Serial.println(temperature);
        retour = false;
    }
    return retour;
}
#endif

void loop()
{
    static const long preReadMs = 1000;
    static bool startup = true;
    static uint8_t cycleCount = 0; // compteur de cycle pour la moyenne 6 minutes

#if defined(CUVE_BLEUE)
    dsTemp.requestTemperatures();
    sleep(preReadMs);

    float temperatureExterieur;
    processTemperature(temperatureExterieur, exterieurTemperature, temperatureExterieurAverage);

    float temperaturePompe;
    processTemperature(temperaturePompe, pompeTemperature, temperaturePompeAverage);

    float temperatureBassin;
    processTemperature(temperatureBassin, bassinTemperature, temperatureBassinAverage);
#endif
    bool cuveHaut = digitalRead(PIN_CUVE_HAUT) == HIGH;
    bool cuveBas = digitalRead(PIN_CUVE_BAS) != HIGH;
    static bool pompeOnMemo = false;
    bool pompeOn = pompeOnMemo;
    if (startup)
    {
        send(cuveBasMsg.set(cuveBas, 0));
        send(cuveHautMsg.set(cuveHaut, 0));
        send(pompeMsg.set(pompeOn, 0));
        send(cuvePrincipalePleineMsg.set(cuvePrincipalePleine, 0));
    }
    if (cuveHaut && !cuvePrincipalePleine)
    {
        // On alume le pompe
        pompeOn = true;
        digitalWrite(pinPompe, HIGH);
    }
    if (cuveBas || cuvePrincipalePleine)
    {
        // On éteint le pompe
        pompeOn = false;
        digitalWrite(pinPompe, LOW);
    }
    if (pompeOn != pompeOnMemo)
    {
        pompeOnMemo = pompeOn;
        send(pompeMsg.set(pompeOn, 0));
    }
#ifdef MY_DEBUG
    Serial.print("Haut: lu = ");
    Serial.print(digitalRead(PIN_CUVE_HAUT));
    Serial.print(", plein = ");
    Serial.println(cuveHaut);
    Serial.print("Bas: lu = ");
    Serial.print(digitalRead(PIN_CUVE_BAS));
    Serial.print(", vide = ");
    Serial.println(cuveBas);
    Serial.print("Pompe: ");
    Serial.println(pompeOn);
#endif

    if (startup)
    {
        startup = false;
    }

    cycleCount++;
    if (cycleCount == cycleCountSize)
    {
#if defined(CUVE_BLEUE)
        if (temperatureExterieurAverage.sampleCount() > cycleCountSize / 2)
        {
            send(temperatureExterieurMsg.set(temperatureExterieurAverage.average(), 1));
        }
        if (temperaturePompeAverage.sampleCount() > cycleCountSize / 2)
        {
            send(temperaturePompeBleueMsg.set(temperaturePompeAverage.average(), 1));
        }
        if (temperatureBassinAverage.sampleCount() > cycleCountSize / 2)
        {
            send(temperatureBassinMsg.set(temperatureBassinAverage.average(), 1));
        }
#endif
        send(cuveBasMsg.set(cuveBas, 0));
        send(cuveHautMsg.set(cuveHaut, 0));
        send(pompeMsg.set(pompeOn, 0));
        send(cuvePrincipalePleineMsg.set(cuvePrincipalePleine, 0));
        cycleCount = 0;
    }
    sleep(cycleMs - preReadMs);
}

void receive(const MyMessage &message)
{
    // We only expect one type of message from controller. But we better check anyway.
    if (message.getType() == V_STATUS)
    {
        Serial.println(message.getSensor());
        switch(message.getSensor())
        {
        default:
        case CHILD_ID_CUVE_HAUT:
        case CHILD_ID_CUVE_BAS:
        case CHILD_ID_POMPE:
            break;
        case CHILD_ID_CUVE_PRINCIPALE_PLEINE:
            cuvePrincipalePleine = message.getBool();
#ifdef MY_DEBUG
            Serial.print("cuvePrincipalePleine = ");
            Serial.print(cuvePrincipalePleine);
#endif
            break;
        }
    }
}

