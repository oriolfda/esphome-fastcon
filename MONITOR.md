# FastCon Monitor

Branca fastcon_monitor. Instal·la el paquet en un ESP32 clàssic independent amb Bluetooth i Wi-Fi de 2,4 GHz. No inclou el transmissor FastCon, ni accions de HA, ni horaris.

## Posada en marxa

1. A ESPHome Device Builder crea fastcon-monitor i copia la configuració de fastcon-monitor.example.yaml. Les adreces de l’exemple són fictícies. Si uses la còpia privada ja preparada, conserva les seves claus i les MAC.
2. A la plantilla pública substitueix els vuit valors per les MAC de QA MAC L1-R4 en ordre L1 a L4 i R1 a R4. Cada valor ha de tenir 12 dígits hexadecimals sense separadors. Defineix wifi_ssid, wifi_password, fastcon_monitor_api_key (32 bytes en base64) i fastcon_monitor_ota a secrets.yaml. La còpia privada només necessita els dos secrets Wi-Fi.
3. Instal·la per USB al nou ESP32. Afegeix-lo a HA amb la clau API pròpia. No necessita permís per executar accions.
4. Durant les proves mantén Horaris, GATT Permanent i BLE Monitor apagats a fastcon-qa. No vinculis els sensors nous amb automatitzacions.

## Validació

Comprova I1 i I2, el diagnòstic GATT de cadascun, el temps en marxa, el motiu de reinici i la memòria. Amb els dos circuits alimentats espera GATT OK als dos abans de provar talls. Apaga només I1 durant 60 s i torna'l a encendre. Repeteix amb I2. Prova també ordres individuals i de grup des de QA. Observa durant 24–48 h si hi ha talls falsos, intents repetits o reinicis.

Un anunci MESH d’una MAC configurada o un enllaç GATT establert confirma presència. El monitor manté una connexió per circuit i inicia connexions d’una en una. Prova fins a quatre adreces diferents i descansa dos minuts. El primer intent sense anuncis usa l’ordre invers de la MAC de Magik Home.

Després de perdre GATT, OFF exigeix almenys 12 s sense nou anunci vàlid, un intent fallit amb una altra bombeta i enllaç actiu a l’altre circuit. Sense prou evidència torna a desconegut al cap de 45 s. Un ON només per anunci caduca als 90 s sense noves evidències. Després d’OFF espera un nou anunci MESH. Si tots dos circuits s'apaguen alhora, no es pot confirmar el tall de tots dos. Un error de ràdio també pot simular un tall. Els sensors estimen alimentació i no mesuren tensió ni l’estat visual de les bombetes.
