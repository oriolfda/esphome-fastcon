# Centre de control del menjador

Comandament ESPHome independent de 320 × 240. El node FastCon continua encarregant-se de BLE i dels horaris. Aquesta pantalla envia ordres a Home Assistant i escolta les entitats del menjador. No porta cap clau Mesh ni envia ordres directes sense HA.

## Instal·lació

Desa primer una còpia del YAML antic de la pantalla. A ESPHome Device Builder crea un dispositiu ESP32 anomenat centre-control, o conserva el nom, Wi-Fi, API xifrada i OTA del dispositiu existent. Utilitza esp32dev i esp-idf. Retira les definicions antigues de display, SPI, touch, LVGL, llums i BLE d’aquest dispositiu. Afegeix aquest paquet al YAML local de la pantalla, mai al de fastcon-qa.

```yaml
packages:
  menjador:
    url: https://github.com/oriolfda/esphome-fastcon
    ref: centre_control
    refresh: 0s
    files:
      - centre_control/panel.yaml
```

Si el repositori és privat, utilitza les mateixes opcions d’autenticació que ja tens a fastcon-qa. Conserva les credencials a secrets.yaml. Per a una instal·lació local també pots copiar la carpeta centre_control al costat del YAML i fer servir `menjador: !include centre_control/panel.yaml` dins de packages.

Després de validar, instal·la per USB si la placa no té OTA. A HA afegeix la integració ESPHome de la pantalla i habilita el permís per executar accions de Home Assistant a les opcions del dispositiu. Comprova que existeixen light.fastcon_qa_qa_l1 i binary_sensor.fastcon_qa_qa_alimentacio_luz_1. Si varia el prefix, sobreescriu cc_prefix a substitutions. Les terminacions es troben a panel.yaml.

## Prova curta

1. Amb alimentació USB, comprova la imatge horitzontal i toca Llums, Grups i Zones. Si els eixos no coincideixen, revisa transform i calibration a hardware.yaml.
2. Comprova I1 i I2. Un interrogant indica estat desconegut. El color ambre indica ON, el blanc OFF i el gris una entitat sense estat vàlid. Sense HA no s’envien ordres i els colors poden conservar l’última lectura.
3. Amb I1 alimentat, toca L1 i comprova el retorn a HA. Canvia L1 des del mòbil i comprova el color. Prova Luz 1 i Tot. El panell no canvia els interruptors físics.
4. Ajusta la retroil·luminació des de l’entitat Pantalla. No hi ha gestió de bateria en aquesta versió.
