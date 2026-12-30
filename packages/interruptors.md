# Prova dels interruptors de Luz 1 i Luz 2

Aquest paquet opcional per al menjador necessita fastcon_controller, l2, r2, luz_1 i luz_2,
Wi-Fi i l'API de Home Assistant. El comandament manual funciona sense activar la prova.

## Calibratge

1. Activa els dos interruptors de paret. Deixa QA BLE Monitor i QA Horaris desactivats.
2. Activa QA BLE Experimental. Prem QA BLE Luz 1 i segueix QA BLE Prova.
   Mantén els dos circuits alimentats 60 s. Quan ho indiqui, talla Luz 1 en 15 s
   i deixa-la sense corrent fins al missatge d'encesa. Torna a encendre-la.
3. Espera el resultat. Repeteix amb QA BLE Luz 2. Evita ordres de llum durant el calibratge.
   Un intent fallit conserva la selecció anterior. Desactivar Experimental cancel·la l'intent.
4. Desactiva Experimental i activa QA BLE Monitor. Comprova els sensors QA Alimentacio Luz 1 i 2.
   Deixa l'ESP connectat almenys dos minuts perquè pugui desar les preferències a la flash.
5. Activa QA Horaris per aplicar les escenes. Els canvis de franja per si sols no executen ordres.
   La prova antiga de colors ha estat substituïda. QA BLE Reset només afecta les captures A–F.

## Funcionament

- L'ESP fa servir l'hora de HA (Europe/Madrid). Sense hora vàlida, amb límits desordenats
  o si falta calibrar algun circuit, no aplica escenes. Configura matinada < dia < nit.
- 23–06 h, una pèrdua estimada apaga l'altre circuit si consta alimentat.
- 06–08 h, un retorn estimat activa R2 al 10% càlid i apaga la resta.
  Si Luz 2 consta sense corrent, QA Alternativa L2 permet usar L2.
  Amb l'alternativa desactivada i Luz 2 absent es manté l'encesa física.
- La resta d'enceses, incloses les nocturnes, apliquen 2700 K al 50% al circuit recuperat.
- L'hora inicial de cada franja, les dues intensitats i el temps OFF es poden ajustar a HA.
  Desactiva QA Horaris per suspendre les ordres. Desactiva QA BLE Monitor per suspendre també
  la sincronització i recalibrar. Els sensors poden conservar la darrera lectura en pausa.

## Limitacions

El calibratge tria la primera adreça BLE que compleix el patró. Pot correspondre a un altre
dispositiu o canviar amb el temps. No és telemetria elèctrica ni confirmació d'estat real.
El monitor exigeix dues recepcions separades per almenys 250 ms i absència durant 75 s
per defecte amb trànsit BLE de fons. Els talls curts es poden perdre. Els focus poden
arrencar a plena intensitat fins a la detecció. La primera lectura no dispara escenes.
No facis servir els sensors com a indicadors de seguretat. Si hi ha falsos positius,
desactiva els horaris i revisa l'historial dels dos sensors abans de recalibrar.
