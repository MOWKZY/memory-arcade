# Metronome Coach

Een slimme Arduino-metronoom die meet hoe je echt oefent.

## Concept

Metronome Coach is voor muzikanten die alleen oefenen. Het toestel geeft de maat aan met geluid en licht, en toont het tempo op een klein scherm.

Een gewone metronoom weet niet of je aan het spelen bent. Deze wel: een afstandssensor controleert of de muzikant voor het instrument zit, en een lichtsensor controleert of de partituur goed verlicht is. In de Coach-modus pauzeert de metronoom wanneer de muzikant weggaat.

Het Node-RED-dashboard maakt van die metingen nuttige antwoorden: hoelang heb ik echt gespeeld, stijgt of daalt mijn tempo, en was er genoeg licht?

## Tier

**Tier 2**

<!-- Verander [ ] in [x] pas nadat je de functie hebt zien werken. -->

- [ ] Twee sensoren: licht (LDR) en afstand (HC-SR04)
- [ ] Minstens 3 invoercomponenten: potentiometer, joystick, LDR, HC-SR04
- [ ] Minstens 1 invoercomponent die we niet in de les gebruikten: TODO welke
- [ ] Een uitvoer op de Arduino reageert op de sensordata
- [ ] Foute seriële berichten worden genegeerd
- [ ] Elke sensor live zichtbaar, met een grafiek en een meter
- [ ] Ruwe waarde (0-1023) naast de omgerekende waarde
- [ ] Waarschuwing op het dashboard bij een drempelwaarde
- [ ] Minstens 2 dashboardknoppen veranderen iets op de Arduino
- [ ] Drempelwaarden instelbaar vanaf het dashboard
- [ ] Minstens 2 geavanceerde statistieken, met resetknop
- [ ] Dashboard met 2 pagina's: Bediening en Statistieken
- [ ] Eigen HTML/CSS in een template-node

## Aansluitingen

| Component | Arduino-pin |
|---|---|
| Knop van de joystick (SW) | 2 |
| HC-SR04 TRIG / ECHO | 3 / 4 |
| Led (met weerstand van 220 ohm) | 5 |
| Passieve buzzer (met weerstand van 220 ohm) | 6 |
| LCD1602 RS / E | 7 / 8 |
| LCD1602 D4 / D5 / D6 / D7 | 9 / 10 / 11 / 12 |
| Potentiometer 10K | A0 |
| Joystick VRx / VRy | A1 / A2 |
| LDR (met weerstand van 10k ohm) | A3 |

Het aansluitschema en de foto's staan in [`/docs`](docs).

## Ruwe waarden en omrekening

De Arduino leest analoge sensoren met een 10-bits omzetter. Elke waarde ligt dus tussen 0 en 1023 (2^10 = 1024 stappen).

- **Tempo:** 0-1023 wordt omgerekend naar 40-208 BPM. Voorbeeld: 512 geeft 124 BPM.
- **Licht:** 0-1023 wordt omgerekend naar 0-100 %. Dit is een relatief niveau, geen lux.
- **Afstand:** duur van de echo in microseconden / 58 = afstand in cm.

## Serieel protocol

9600 baud, één tekstbericht per regel, afgesloten met `\n`.

**Van Arduino naar Node-RED**

| Bericht | Betekenis |
|---|---|
| `S,1,120,4,0,512,640,45` | actief, BPM, maatsoort, modus, potentiometer ruw, licht ruw, afstand in cm |
| `B,37,1,120` | nummer van de tel, plaats in de maat, BPM |

**Van Node-RED naar Arduino**

| Commando | Toegelaten waarden |
|---|---|
| `RUN:1` | 0 pauze, 1 starten |
| `BPM:120` | 40 tot 208 |
| `SIG:3` | 2, 3 of 4 |
| `MODE:1` | 0 Vrij, 1 Coach |
| `LUM:30` | drempel voor licht, 0 tot 100 % |
| `DIST:80` | drempel voor aanwezigheid, 10 tot 150 cm |
| `RST:1` | metronoom resetten |

De Arduino antwoordt met `OK` of `ERR`.

## Live statistieken

| Statistiek | Waarom nuttig |
|---|---|
| Voortschrijdend gemiddelde van de laatste 20 BPM-waarden | Toont het huidige werktempo |
| Trendpijl (stijgend, dalend, stabiel) | Toont of de oefening versnelt |
| Minimum en maximum BPM met tijdstip | Toont het snelheidsrecord en wanneer dat was |
| Tijd onder de lichtdrempel | Waarschuwt voor slechte verlichting van de partituur |
| Echte oefentijd | Telt alleen als de metronoom loopt en de muzikant aanwezig is |

## Het project starten

1. Bouw de schakeling volgens de tabel hierboven.
2. Open de sketch in `/arduino` met de Arduino IDE. De bibliotheek `LiquidCrystal` is nodig.
3. Kies **Arduino Uno** en de juiste COM-poort (TODO: nummer), en upload de sketch.
4. Sluit de seriële monitor. Maar één programma tegelijk kan de COM-poort gebruiken.
5. Installeer in Node-RED `node-red-node-serialport` en TODO: naam van de dashboardmodule.
6. Importeer `/node-red/flows.json`, kies de COM-poort in de seriële nodes en klik op Deploy.
7. Open het dashboard.

## Proces en reflectie

<!-- Maximaal 1 pagina. Schrijf dit zelf: je krijgt er vragen over tijdens de verdediging. -->

**Mijn plan en wat er echt gebeurde:** TODO

**Mijn grootste probleem en hoe ik het oploste:** TODO

**Wat ik anders zou doen:** TODO

## Bronnen en hulpmiddelen

- Arduino IDE en Node-RED
- Claude (AI-assistent): aansluitgids, testprogramma's per component, ontwerp van het seriële protocol en de statistieken, eerste versie van deze README, stap-voor-stapbegeleiding en hulp bij fouten
- TODO: andere tutorials of hulp
