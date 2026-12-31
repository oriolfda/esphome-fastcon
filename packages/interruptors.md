## Vista diària de fastcon-qa

El paquet de detecció declara dos dispositius fills, FastCon QA Llums
i FastCon QA Grups. Els controls de cada tipus apareixen a la seva fitxa.
El node principal conserva els ajustos i els identificadors de xarxa.
Després de l’OTA comprova les entitats de llum i les automatitzacions
que seleccionen un dispositiu sencer. A Sensors hi ha les dues
alimentacions. A Configuració hi ha QA Horaris, les hores, les brillantors, les
fonts d’alimentació, les MAC, Usar MAC, BLE Monitor i GATT Permanent.
A Diagnòstic es pot consultar el darrer resultat dels horaris de cada circuit.

Per separar Llums i Grups al mateix tauler, afegeix una targeta manual a
Home Assistant i enganxa-hi el contingut de [fastcon-qa-card.yaml](fastcon-qa-card.yaml).
Fa servir el prefix fastcon_qa_qa_ de la pantalla. Adapta els identificadors
si els has canviat a HA. Un toc commuta i una pulsació llarga obre el detall.
La targeta no s’inclou al firmware ESPHome.

Els ID, temporitzadors tècnics, proves i traces són interns. Continuen
funcionant a l’ESP. Si alguna automatització externa en depèn o necessites
les eines de manteniment, afegeix aquesta opció a les substitucions del
YAML local abans de compilar (conserva les altres substitucions).

```yaml
substitutions:
  fastcon_hide_tools: "false"
```

Per tornar a la vista diària elimina aquesta línia i torna a instal·lar
el firmware. Les instruccions de prova següents pressuposen la vista completa.

# Prova dels interruptors de Luz 1 i Luz 2

Aquest paquet opcional per al menjador necessita fastcon_controller, l2, r2, luz_1 i luz_2,
Wi-Fi i l'API de Home Assistant. El comandament manual funciona sense activar la prova.

## Adreces de Magik Home

Amb QA Horaris i QA BLE Monitor desactivats, enganxa a QA MAC L1-R4 vuit MAC
de dotze dígits hexadecimals cadascuna, sense dos punts, separades per comes
sense espais, en ordre L1,L2,L3,L4,R1,R2,R3,R4. El text es desa a l'ESP i és
visible des de HA. No el publiquis al repositori.

QA MAC Luz 1 i QA MAC Luz 2 compten anuncis independentment del monitor.
Cada línia mostra recompte / segons des del darrer anunci / interval màxim
entre anuncis en ms. Un guió indica cap recepció. C1 o C2 indica coincidència
amb el calibratge anterior. Les estadístiques es reinicien en arrencar o
editar el text. Un únic anunci encara no proporciona cap interval.

Si apareixen adreces dels dos circuits, activa QA Usar MAC i QA BLE Monitor.
Comprova els sensors amb els horaris desactivats. En mode MAC es fan servir
només les adreces introduïdes. Desactiva QA Usar MAC per recuperar el calibratge.
Cap dels modes confirma alimentació elèctrica o compatibilitat GATT.

## Calibratge

1. Activa els dos interruptors de paret. Deixa QA BLE Monitor i QA Horaris desactivats.
2. Activa QA BLE Experimental. Prem QA BLE Luz 1 i segueix QA BLE Prova.
   Mantén els dos circuits alimentats 60 s. Quan ho indiqui, talla Luz 1 en 15 s
   i deixa-la sense corrent fins al missatge d'encesa. Torna a encendre-la.
3. Espera els 45 s complets després del missatge d'encesa. La prova conserva
   fins a quatre adreces vistes als dos trams inicials, absents durant el tall i
   rebudes almenys dues vegades en tornar. Exclou les de l'altre circuit.
   Si hi ha més de quatre candidates, es comprova en la mateixa captura quines
   emeten en almenys quatre dels sis intervals inicials de 10 s, inclòs l'últim,
   i en dos intervals diferents en tornar, un dins dels primers 20 s.
   Si en queden zero o més de quatre, es conserva el calibratge anterior.
   QA BLE Prova mostra els recomptes. Encén el circuit de seguida quan ho demani.
   Les adreces són indicis, no identitats verificades. Per aprofitar la detecció
   conjunta cal repetir el calibratge anterior d'una sola adreça. Repeteix amb QA BLE Luz 2. Evita ordres de llum durant el calibratge.
   Un intent fallit conserva la selecció anterior. Desactivar Experimental cancel·la l'intent.
4. Desactiva Experimental i activa QA BLE Monitor. Comprova els sensors QA Alimentacio Luz 1 i 2.
   Deixa l'ESP connectat almenys dos minuts perquè pugui desar les preferències a la flash.
5. Activa QA Horaris per aplicar les escenes. Els canvis de franja per si sols no executen ordres.
   La prova antiga de colors ha estat substituïda. QA BLE Reset només afecta les captures A–F.

## Funcionament

- L'ESP fa servir l'hora de HA (Europe/Madrid). Sense hora vàlida ni hora de prova, amb límits desordenats
  o si falta calibrar algun circuit, no aplica escenes. Configura matinada < dia < nit.
- 23–06 h, una pèrdua prolongada estimada apaga l'altre circuit si consta alimentat.
- 06–08 h, un retorn després d’un tall llarg activa R2 al 10% càlid i apaga la resta.
  Si Luz 2 consta sense corrent, QA Alternativa L2 permet usar L2.
  Amb l'alternativa desactivada i Luz 2 absent es manté l'encesa física.
- La resta d'enceses, incloses les nocturnes, apliquen 2700 K al 50% al circuit recuperat.
- L'hora inicial de cada franja, les dues intensitats i el temps OFF es poden ajustar a HA.
  Desactiva QA Horaris per suspendre les ordres. Desactiva QA BLE Monitor per suspendre també
  la sincronització i recalibrar. Els sensors poden conservar la darrera lectura en pausa.

## Detecció i escenes

- QA Deteccio OFF segons (5 s, ajustable entre 2 i 20) estima l'apagada a partir
  de l'últim anunci només després de 60 s de recepció regular (intervals com a màxim de 4,5 s o la meitat del llindar si és més gran) i amb trànsit BLE de fons posterior. El primer anunci
  indica ON. Es combina el trànsit de totes les adreces del circuit.
  El temps OFF ràpid és el màxim entre el valor configurat i el doble de la
  separació més gran observada durant la ratxa estable. QA BLE Senyal el mostra en ms. Després de cada retorn es torna a comprovar la regularitat.
- QA OFF irregular segons (90 s, configurable de 60 a 300) substitueix el llindar
  ràpid si el circuit no té una cadència estable. El diagnòstic mostra el temps
  des de l'últim anunci i el llindar. Per inferir OFF cal trànsit BLE posterior
  rebut durant els darrers 15 s, inclòs el de l'altre circuit. Si falta, apareix
  Esperant trafic BLE. Cal haver vist el circuit almenys un cop en mode automàtic.
  Un tall més curt que el llindar pot passar desapercebut. Una absència de ràdio
  més llarga amb corrent pot semblar un tall.
- QA Espera OFF segons (30 s per defecte, es conserva el valor anterior) compta des
  del mateix últim anunci. De nit, cada OFF detectat apaga immediatament l’altre circuit alimentat.
  El llindar només condiciona l’escena de retorn i la sincronització dels indicadors del circuit tallat.
  Els temps no se sumen. Amb 90/30 s i senyal irregular es declara OFF als 90 s.
  Exemple amb senyal estable i 5/30 s: un tall de 10 s no genera cap ordre en tornar.
- QA Font alimentacio Luz 1/2 permet forçar ON o OFF. En tornar a Auto BLE es conserva
  la lectura visible fins al primer anunci, sense escena. Internament el circuit queda
  indeterminat fins llavors, també en arrencar. QA BLE Senyal Luz 1/2 mostra l'espera
  o els segons des de l'últim anunci. Si no arriba cap senyal amb corrent, recalibra.
- QA Hora de prova simula l'hora per als horaris durant 30 minuts.

La presència BLE és una estimació. Un emissor poc freqüent, una adreça canviant o un
calibratge equivocat poden produir falsos OFF. La finestra de recepció és de 80 ms
cada 120 ms. Comprova l'historial amb QA Horaris desactivat abans d'automatitzar.
No facis servir aquests sensors com a indicadors de seguretat.

## QA BLE Recepcio

Amb el monitor aturat, RX compta anuncis rebuts i mostra l'antiguitat del darrer
en segons si RX és positiu. C1 i C2 compten coincidències amb les adreces calibrades.
MAC indica adreces exactes, INV adreces amb els bytes invertits i DADES seqüències
de sis bytes dins de l'anunci o la resposta d'escaneig en qualsevol ordre dels dos.
MAC i INV compten als sensors individuals i, amb QA Usar MAC activat, al monitor.
Conserva l'ordre original de Magik Home. Cada paquet es compta una sola vegada,
amb preferència per la coincidència exacta. DADES només serveix per diagnosticar.
Els comptadors es reinicien en editar les MAC o reiniciar l'ESP.

## Prova RX amb reenviaments reals

Mantén tots dos circuits alimentats i les vuit MAC configurades. Desactiva Monitor,
Horaris i Experimental. QA Usar MAC és indiferent. Prem QA Inicia prova RX i, en
menys de 60 s, canvia la brillantor de QA Llum (grup 229) a un valor positiu.
Aquesta ordre encén tot el grup. La prova en repeteix el contingut amb una nova
seqüència sis vegades. Pot canviar llums que estiguin en un altre estat.
No facis servir els interruptors, altres apps o automatitzacions durant la prova.
QA Atura prova RX cancel·la futurs enviaments. Una altra ordre local la cancel·la.

Després de 10 s de pausa registra 30 s sense ordres i envia cada 10 s.
QA Prova RX Luz 1 i Luz 2 mostren per bombeta finestres de 5 s amb almenys un anunci
de sis en repòs / de sis després de transmetre / mitjana en ms fins al primer anunci
dels intents amb detecció. El temps comença quan la pila BLE accepta iniciar la
publicitat. No és una marca de temps de ràdio ni una confirmació de recepció.
Els resultats duren fins a la prova següent o el reinici.

## Prova GATT

Deixa els dos circuits alimentats i les MAC desades. Atura Monitor, Horaris,
Experimental i RX. Tanca Magik Home. Selecciona QA GATT Bombeta (Auto agafa la
primera de les vuit que emeti) i prem QA GATT Inicia. Espera QA GATT Estat.
Hi ha fins a 180 s per observar un anunci i 30 s per establir la connexió.
Si apareix GATT OK, pots apagar l'interruptor indicat durant la finestra
de 90 s per veure si l'enllaç cau. QA GATT Atura demana la desconnexió.
La prova no escriu característiques ni modifica la il·luminació. Pot ocupar
temporalment la ràdio. Un intent fallit no descarta compatibilitat GATT.
La pèrdua d'enllaç no identifica per si sola la causa del tall.

## Monitor GATT permanent (QA)

Amb les vuit MAC desades, desactiva Horaris i Monitor, activa QA GATT Permanent i torna a activar QA BLE Monitor. El mode permanent utilitza directament les quatre MAC de cada circuit, independentment de QA Usar MAC. Mantén les fonts en Auto BLE. Tanca nRF Connect i arrenca els circuits un a un si cal per obtenir anuncis connectables. La primera connexió sincronitza sense escenes. No cal prémer GATT Inicia (prova manual).

QA GATT Timeout permet demanar entre 1 i 5 s, inicialment 2 s. Després de 8 s d'enllaç es demana l'ajust una vegada per valor i connexió. QA BLE Senyal mostra el temps negociat en ms quan es pot llegir. En cas de pèrdues espúries, augmenta el valor. La pèrdua GATT és una estimació de tall, també pot ser una fallada de ràdio. El monitor espera un altre anunci per reconnectar. Sense enllaç inicial no dedueix OFF. El llindar d'escenes compta des de la pèrdua detectada fins al primer anunci MESH reconegut o la reconnexió, el que arribi abans. De nit una pèrdua de ràdio també pot apagar l’altre circuit immediatament. Valida els dos circuits abans d'activar Horaris.

### Reconnexió per circuit

El monitor permanent accepta qualsevol de les quatre MAC del circuit amb nom MESH_ o servei 1828 anunciat. QA GATT Estat mostra la bombeta seleccionada. Si falla un intent, prioritza una altra bombeta amb anunci recent. El primer anunci vàlid publica ON sense esperar GATT. El diagnòstic indica MESH ON fins que es recupera l’enllaç. La primera detecció i els talls curts no activen escenes d’encesa. La reconnexió posterior no repeteix l’acció. Si la connexió falla, es conserva l’últim ON observat. Un segon tall abans de recuperar GATT pot passar desapercebut perquè falta l’enllaç que permet detectar OFF.

### Diagnòstic d’horaris
Activa QA Horaris i QA BLE Monitor amb les fonts en Auto BLE. QA Horaris Luz 1 i Luz 2 indiquen l’última decisió automàtica per circuit. Una ordre indica la selecció de l’escena, sense confirmació de recepció. Canviar l’hora de prova no genera cap ordre. El tall llarg es mesura des de l’OFF detectat. GATT dona prioritat a la transmissió durant 1,1 s. Sense GATT, un silenci MESH no força OFF.

### Reintents del matí
Després de regular R2 (o L2 com a alternativa), s’apaguen els altres membres del circuit als 300 ms. Es repeteixen els OFF individuals 650 i 1300 ms després si continuen en OFF lògic, la bombeta seleccionada segueix en ON i el circuit té alimentació. Cada passada ajorna els nous intents GATT 1,1 s. No hi ha confirmació física de recepció.

## Arrencada sense anuncis

Amb Auto BLE, monitor i GATT permanent, cada circuit pendent pot iniciar
una connexió directa al cap de cinc segons. Els anuncis recents tenen prioritat.
El controlador desa per circuit la darrera adreça GATT connectada, el tipus
i la posició. En reiniciar comprova que encara correspongui a la llista MAC.
El primer cop no hi ha dades desades. Sense historial es prova la MAC de
Magik Home en ordre invers, primer amb tipus públic i després aleatori.
L'ordre de prova és 2, 3, 4, 1 per circuit, amb una pausa de cinc segons
després de cada fallada. S'ometen duplicats i adreces ambigües entre circuits.

Una connexió directa necessita una bombeta connectable. Una adreça desada
no acredita alimentació. Sense connexió ni anunci Mesh el sensor queda
desconegut. Un anunci posterior pot reactivar la detecció normal.
A QA Horaris, «desada» indica l'últim enllaç i «directa» una MAC configurada.
