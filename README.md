# Memory Arcade: Simon-geheugenspel met Arduino en Node-RED

**Tier: 2** (vink pas af wat je zelf getest hebt, we controleren het tijdens de demo)

## Concept (max. 150 woorden): SCHRIJF DIT IN JE EIGEN WOORDEN
> Wat is het object, voor wie, waarom zijn de data interessant?
> Voorbeeld van de inhoud: een Simon-spel met 4 gekleurde LEDs en knoppen. De speler herhaalt een steeds langere
> kleurenreeks. Het dashboard bewaakt scores en toont inzichten: reactietijd, trend (word je moe?), welke kleur
> je het vaakst fout doet en een klassement per speler. Starten kan met een handzwaai (ultrasoon), de joystick
> of het dashboard. Een lichtsensor zet de LEDs automatisch in nachtmodus.

## Tier 2 checklist
- [ ] Duidelijk concept (wie, wat, waarom)
- [ ] Minstens 2 verschillende sensoren: ultrasoon (handzwaai) en LDR (lichtniveau)
- [ ] Minstens 1 output/actuator die reageert: 4 LEDs, passieve buzzer
- [ ] Arduino stuurt data via serieel
- [ ] Node-RED valideert (regex) en splitst berichten, foute berichten worden genegeerd
- [ ] Dashboard: grafiek (historiek) + gauge per sensor
- [ ] Minstens 2 live statistieken
- [ ] Minstens 1 drempelalarm (donker-melding)
- [ ] Analoge sensor met ruwe waarde (0–1023) naast de omgezette waarde + uitleg (LDR)
- [ ] Nette, becommentarieerde code met functies, `millis()` in plaats van `delay()`
- [ ] 3 inputcomponenten, waarvan minstens 1 niet in de les gebruikt: 4 knoppen, joystick, potmeter, ultrasoon
- [ ] Tweewegscommunicatie: minstens 2 bedieningselementen (spel aan/uit, modus, tijd per druk, geluid, drempel)
- [ ] Drempels instelbaar vanaf het dashboard (donker-drempel, tijd per druk)
- [ ] Rijke statistieken: rollend gemiddelde, trendpijl, aantal drempelgebeurtenissen, tijd boven/onder drempel, min/max met timestamp + resetknop
- [ ] Dashboard op 3 tabs (Spel, Scores, Instellingen)
- [ ] Eigen HTML/CSS in template-nodes (speelpads, statistieken, klassement)
- [ ] Minstens 10 commits over minstens 3 verschillende weken
- [ ] Bedradingsschema en minstens 2 foto's in /docs
- [ ] Demovideo van 2–3 minuten

## Onderdelen en pinnen
| Functie | Onderdeel | Pin |
|---|---|---|
| Output | 4 LEDs (rood, groen, blauw, geel) elk met 220 Ω naar GND | D5, D6, D9, D10 (PWM, dimbaar) |
| Input | 4 drukknoppen, andere poot naar GND | D2, D3, D4, D7 |
| Output | Passieve buzzer | D8 |
| Sensor | HC-SR04 ultrasoon (trig / echo) | D11 / D13 |
| Input | Joystick: VRx naar A2, SW naar D12, +5V, GND | A2, D12 |
| Sensor (analoog) | LDR: 5V – LDR – A0 – 10 kΩ – GND | A0 |
| Input (analoog) | Potmeter (middelste poot) = snelheid | A1 |
| Seed | A5 blijft onaangesloten (willekeurig getal voor de reeks) | A5 |

Knop 1 hoort bij de rode LED, knop 2 bij groen, knop 3 bij blauw, knop 4 bij geel.
De LCD is bewust weggelaten: de pinnen waren nodig voor LEDs en knoppen, het dashboard toont de status.

## Berichtformaat
Arduino naar Node-RED (9600 baud, één regel per bericht):
```
D;L=512;P=700;U=23.4;G=2;M=0;V=450;S=5       status, 2x per seconde
E;START;M=0                                  spel begint
E;PRESS;I=3;C=1;X=1;MS=412                   druk: verwachte kleur C, gedrukte kleur X, reactietijd in ms
E;TIMEOUT;I=3;C=1                            te laat
E;OVER;N=6;M=0                               game over, N = voltooide rondes
```
L ruwe LDR (0–1023), P ruwe potmeter (0–1023), U afstand (cm), G toestand (0 wacht, 1 toont, 2 invoer, 3 over, 4 gewonnen),
M modus (0 klassiek, 1 omgekeerd, 2 snel), V ms per noot, S reekslengte.

Node-RED naar Arduino:
```
C;START=1|0   C;MODE=0|1|2   C;TMO=ms   C;DARK=pct   C;SOUND=1|0   C;RESET=1
```

## Live statistieken en waarom ze nuttig zijn
- Rollend gemiddelde van de reactietijd (laatste 10 drukken): toont je tempo zonder ruis.
- Standaardafwijking: hoe regelmatig reageer je.
- Trendpijl: een stijgende reactietijd wijst op vermoeidheid of onzekerheid.
- Fouten per kleur: *welke kleur* je het vaakst mist (inzicht, geen ruwe teller).
- Snelste en traagste druk met tijdstip, record per modus, klassement per speler.
- Licht: tijd onder de donker-drempel en aantal keer dat het donker werd.
- Omzetting LDR: 10-bit ADC (0–1023) → spanning (×5/1023) → percentage licht.

## Installatie en gebruik
1. Arduino IDE: geen extra bibliotheken nodig. Upload `/arduino/memory_arcade/memory_arcade.ino`.
2. Node-RED: palette installeren van `node-red-node-serialport` en `node-red-dashboard`.
3. Importeer `/node-red/flows.json`, open de serial-config en kies je COM-poort (standaard COM3).
4. Sluit de Serial Monitor van de Arduino IDE (de poort kan maar door één programma gebruikt worden).
5. Dashboard: `http://localhost:1880/ui`.

Standaardwaarden (moeten overeenkomen na een herstart): tijd per druk 5 s, donker-drempel 25 %, geluid aan, modus klassiek.

## Bouwvolgorde (test elk onderdeel apart)
1. LEDs en knoppen: knop 1 laat LED 1 branden, enz.
2. Buzzer: een toon per knop.
3. LDR en potmeter: lees de ruwe waarden in de Serial Monitor.
4. Ultrasoon: afstand in cm, kijk of een hand op 10 cm herkend wordt.
5. Joystick: waarden links/rechts en indrukken.
6. Volledige sketch uploaden, dan pas Node-RED.

## Process en reflectie (max. 1 pagina): SCHRIJF DIT ZELF
- Plan versus realiteit
- Grootste probleem en hoe je het oploste
- Wat doe je een volgende keer anders
- Bronnen en tools (tutorials, forums, AI-assistent): noteer eerlijk wat je door een AI liet genereren en wat je zelf aanpaste. Je moet alles kunnen uitleggen en live kunnen aanpassen.
