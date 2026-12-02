#include "bluetooth.h"
#include "configuracion.h"
#include "estado.h"
#include "comandos.h"

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

static BLECharacteristic *pCaracteristica = nullptr;

// SE EJECUTA CUANDO EL CELULAR SE CONECTA O SE DESCONECTA
class MisServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *servidor) override {
    celularConectado = true;
    Serial.println("CELULAR CONECTADO");
  }
  void onDisconnect(BLEServer *servidor) override {
    celularConectado = false;
    Serial.println("CELULAR DESCONECTADO");
    BLEDevice::startAdvertising();   // VUELVE A ANUNCIARSE PARA PODER RECONECTAR
  }
};

// SE EJECUTA CADA VEZ QUE EL CELULAR ESCRIBE ALGO
class MisCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *caracteristica) override {
    auto datos = caracteristica->getValue();

    String texto = "";
    for (size_t i = 0; i < datos.length(); i++) {
      texto += (char)datos[i];
    }

    Serial.print("Recibido: ");
    Serial.println(texto);
    procesarComando(texto);
  }
};

void iniciarBluetooth() {
  BLEDevice::init(NOMBRE_BLE);
  BLEServer *servidor = BLEDevice::createServer();
  servidor->setCallbacks(new MisServerCallbacks());
  BLEService *servicio = servidor->createService(SERVICE_UUID);
  pCaracteristica = servicio->createCharacteristic(
      CHARACTERISTIC_UUID,
      BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_NOTIFY);
  pCaracteristica->addDescriptor(new BLE2902());   // NECESARIO PARA PODER ENVIAR AL CELULAR
  pCaracteristica->setCallbacks(new MisCallbacks());
  pCaracteristica->setValue("Hola");
  servicio->start();
  BLEAdvertising *anuncio = BLEDevice::getAdvertising();
  anuncio->addServiceUUID(SERVICE_UUID);
  BLEDevice::startAdvertising();
  Serial.println("BLE listo. Escribe ? para ver el estado, o S1=30 para cambiar una zona.");
}

void enviarZonaAlCelular() {
  static int zonaEnvio = 1;
  if (!celularConectado || pCaracteristica == nullptr) return;
  String mensaje = datosZona(zonaEnvio);
  pCaracteristica->setValue(mensaje.c_str());
  pCaracteristica->notify();
  Serial.println("ENVIADO AL CELULAR: " + mensaje);   // BORRA ESTA LINEA SI TE MOLESTA EN EL MONITOR
  zonaEnvio++;
  if (zonaEnvio > NUM_ZONAS) zonaEnvio = 1;
}
