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
4. Ajusta la retroil·luminació des de l’entitat Pantalla. Després de 30 s sense tocar-la s’apaga. El primer toc la desperta sense enviar ordres de llum. La disposició és L1 L2 R1 R2 a dalt i L3 L4 R3 R4 a baix. El tàctil fa servir el perfil dev de 50 ms i llindar 350.

## Bateria

La lectura de GPIO34 conserva el factor 2 i la corba de l’antic panell. El percentatge és aproximat. El signe + i Battery Charging indiquen una pujada de tensió estimada durant 30 s amb retroil·luminació estable després de 20 s de marge. No mesuren la connexió USB. El LED indica vermell per sota del 50%, blau des del 50% i verd al 100% quan es detecta aquesta pujada. Sense lectura plausible apareix --%. No es pot distingir sempre una placa alimentada només per USB. La comprovació de 3,3 V només apaga la retroil·luminació.

## Ambients

La quarta pestanya activa sis escenes natives de Home Assistant amb scene.turn_on.
A Configuració → Automatitzacions i escenes → Escenes crea una escena o edita'n
una d'existent. Tria les entitats i desa els seus estats. A Configuració →
Dispositius i serveis → Entitats comprova l'identificador. El nom visible és lliure.

| Posició | Identificador |
|---|---|
| 1 | scene.cc_ambient_1 |
| 2 | scene.cc_ambient_2 |
| 3 | scene.cc_ambient_3 |
| 4 | scene.cc_ambient_4 |
| 5 | scene.cc_ambient_5 |
| 6 | scene.cc_ambient_6 |

Per evitar canviar referències d'altres automatitzacions, crea una escena nova
si l'existent ja està en ús. No cal editar YAML ni recompilar per canviar noms
o estats. Els botons sense nom rebut queden atenuats. Els accents es mostren
simplificats. Evita incloure alhora un grup i els seus membres amb ordres oposades.
Una escena s'activa amb un toc i es pot tornar a aplicar. No té estat ON/OFF.
