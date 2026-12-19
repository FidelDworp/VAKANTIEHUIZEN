# Ysermonde (Nieuwpoort)

Vakantiehuisje met een Vaillant-gasdoorstromer (geen boiler) en een Telenet-internetaansluiting (coax, vast publiek IP). Eerste doel: de **energiemeter uitlezen en loggen** (HomeWizard P1: elektriciteit + gas). Daarna verwarming, lampen en sensoren, en toegang van buitenaf via port forwarding met login.

Gemeenschappelijke techniek (sketch, `/json`, Sheet): [TECHNIEK.md](TECHNIEK.md).

**Stand 18/12/2026:** de controller hangt in Ysermonde (v1.24, `192.168.20.10`), leest de Proliphix en de HomeWizard P1 en logt elke 5 min naar de Sheet. Van buitenaf bereikbaar via port forwarding met login. Volgende stap: definitieve montage (zie §6).

---

## 1. Verschillen met de Sjalay

| | Sjalay | Ysermonde |
|---|---|---|
| Verwarming | WOLF-ketel, relais op E1 | Vaillant-doorstromer, relais als **maakcontact** op de thermostaatklemmen (nu de Proliphix-thermostaat) → zelfde regeling |
| Warm water | boiler 155 l, relais 2 + boilersensor | **geen** (doorstromer) → "SWW-boiler aanwezig" = Nee |
| Lampen | pixels + Shelly's | Shelly-stopcontacten (per pixel `ip:naam`) |
| Meters | — | elektriciteit + gas via **HomeWizard P1**; later water |
| Internet | 4G | Telenet (coax), vast publiek IP |
| Toegang van buitenaf | RPi + Tailscale | **port forwarding** op de Telenet-modem, met login (v1.15), géén RPi |

## 2. Hardware

**Shield v1.0** ("ESP32-C6 shield v1.0 by iTroniX") met een QSZNTEC-devkit (DOIT ESPC6-32, **16 MB**, twee USB-C: "UART" en "USB"). Pinnen zoals de Sjalay, dus zelfde sketch:

| Functie | Pin | Op de print |
|---|---|---|
| DS18B20 T-Bus | IO3 | RoomSense "3 T-Bus" |
| Pixels data | IO4 | OPTIONAL "4 Pixels" + PIXEL-LINE (GND/4/5V) |
| PIR MOV1 | IO5 | RoomSense "5 Mov1" |
| DHT22 | IO6 | RoomSense "6 DHT22" |
| LDR1 | IO1 | RoomSense "1 LDR1" |
| **Relais 1 (verwarming)** | **IO10** | OPTIONAL **"10 TSTAT"** |
| I2C SDA / SCL (SCD41) | IO13 / IO11 | I2C-header (4k7 pull-ups) |

**Aandachtspunten**
- **Geen 5 V op de OPTIONAL-connector.** De relaismodule krijgt 5 V en GND van de **PIXEL-LINE-header**; signaal op "10 TSTAT".
- **Relaismodule MET optocoupler** (817C/PC817 naast elk relais, actief-laag, jumper Vcc–JDVcc laten staan). Bedrading (26/11): Gnd → PIXEL-LINE GND, In1 → "10 TSTAT", Vcc → PIXEL-LINE 5V. COM + NO → thermostaatklemmen van de Vaillant (**eerst de spanning daarop meten**). Geen sketchwijziging nodig.
- **Een nieuwe relaismodule eerst testen:** In1 tegen GND → aan; tegen 3v3 → **uit**; los → uit.
- **Niet gebruiken:** de 2-relaismodule **zonder** optocoupler (PNP-ingang op 5 V: bleef aan bij 3,3 V, In1 stond op 4,24 V) en MOSFET-modules (niet potentiaalvrij).
- **IO2** ("LDR2") is in de sketch relais 2 (SWW): geen LDR2 aansluiten. **IO19** ("MOV2") is relais 3 (uitgang): geen PIR op MOV2.
- Zonder betrouwbare kamertemperatuur blijft relais 1 uit, ook in handmatige modus (veiligheidsregel). Voor een relaistest dus een RoomSense of DS18B20 aansluiten.
- **Voeding:** USB-C met een gewone 5 V-lader volstaat; later de schroefklem "Power IN". Nooit twee voedingen tegelijk.

## 3. Meters en HomeWizard P1

- **Elektriciteit:** Sagemcom Siconia XT211, **driefasig**, Fluvius. P1-poort achter het lichtgroene klepje linksonder (gebruikerspoort, open bij Fluvius; na 2 jaar opnieuw aanvragen). Tarief 1 = dag (1.8.1), 2 = nacht (1.8.2), bevestigd op de meter.
- **Gas:** Apator Metrix UG G4 iSMART2, draadloze M-Bus naar de elektriciteitsmeter → zit in het P1-telegram.
- **Water:** aparte meter onderaan in de kast, niet via P1 (later, methode nog te bekijken).
- **Dongle:** HomeWizard Wi-Fi P1 Meter (HWE-P1), geplaatst 18/12 in de meterkast (keukenkast naast de oven), Wi-Fi OK.
- **Uitlezing (v1.14):** de controller leest elke 10 s `http://<ip-dongle>/api/v1/data` (lokale API, aan te zetten in de HomeWizard Energy-app). Alle velden staan in TECHNIEK §8 (`pa`–`pv`).

## 4. Netwerk (stand 18/12)

Eigen reeks **`192.168.20.x`** (thuis `0.x`, Sjalay `50.x`), zodat Tailscale naar thuis ook op de Wi-Fi van het huisje werkt.

| Toestel | Adres | Hoe |
|---|---|---|
| Telenet-modem | `192.168.20.1` | |
| Controller | **`192.168.20.10`** | vast, in `/settings`; mDNS `ysermonde.local` |
| Proliphix | **`192.168.20.30`** | vast, in zijn eigen menu Network Settings; controller leest hem lokaal op poort 80 |
| HomeWizard P1 | `192.168.20.217` | **DHCP** (dongle kan geen vast IP, modem kan niet reserveren); in Mijn Telenet als **"Home 4a:a1:08"** (MAC `5C:2F:AF:4A:A1:08`) |

**Modem-instellingen:** enkel via **Mijn Telenet → Je thuisnetwerk → Modem → Geavanceerde instellingen** (expertinstellingen ontgrendelen). Geen DHCP-reservatie: vaste adressen stel je in het toestel zelf in, **onder .100** (Telenet deelt .2xx uit). Toestellen met een vast IP staan vaak niet in "Verbonden toestellen"; dat is normaal.

**Port forwarding** (getest 18/12 via 4G): extern **8080 → `.10:80`** (controller, login) en extern **8090 → `.30:80`** (Proliphix), TCP. Openen met `http://<publiek IP>:8080`. Poorten 25/53/135/137/139/161/162/445/1080 zijn bij Telenet niet toegelaten.

## 5. Bij problemen

- **Niets bereikbaar / geen Wi-Fi:** de Telenet-modem hangt → modem herstarten (gebeurde 18/12).
- **"P1 geen antwoord":** de dongle kreeg na een modemherstart een ander adres → in Mijn Telenet "Home 4a:a1:08" opzoeken en het IP in `/settings` aanpassen.
- **Van buitenaf onbereikbaar:** altijd testen van buiten het huisnetwerk (gsm op 4G of hotspot); vanop de Wi-Fi van het huisje werkt het publieke IP vaak niet. Is het publieke IP veranderd: Mijn Telenet → WAN-configuratie.
- **Nooit twee toestellen hetzelfde vaste IP geven** (18/12 kreeg de controller eerst per vergissing `.30` van de Proliphix → IP-conflict).
- **Proliphix onbereikbaar** terwijl de rest werkt (19/12 06:55–09:25, vanzelf hersteld): stekker van de injector 10 s uit. Voeding = zelfgemaakte injector, 24 V DC over blauw/bruin; vervangen bij aanhoudende problemen, zie [PROLIPHIX §13b](PROLIPHIX.md).
- **Proliphix herstart** ±4× per dag uit zichzelf; de controller telt dat (`/advanced`) zonder mail. Een mail komt pas als hij langer dan 10 min onbereikbaar is. Zie [PROLIPHIX §13](PROLIPHIX.md).
- **OTA van op afstand** kan via poort 8080; liefst als er niemand in het huisje is.

## 6. Montage (gepland 19/12) en open punten

- **Controller** (19/12 gemonteerd) in de **badkamer** onder de ketel (**Bulex Thema Condens F 24/30**, Vaillant-groep), links naast de leidingen; RSSI −55 dBm. Voeding: tijdelijk de oude kleine 5 V-adapter uit de Sjalay; daardoor hangt de 12 V-driver van de badkamerradio los (beide stopcontacten bezet: ketel + controller). Plan: de 12 V + 5 V-combivoeding uit de Sjalay meebrengen (controller + radio), in de Sjalay een **nieuwe 5 V ≥ 2 A-adapter** (niet het oude blokje: gaf daar brown-outs). Na de montage "Reset" in de Sheet volgen (BO = brown-out).
- Oorspronkelijk plan: **controller** op een houten plaat in de badkamer, rechts boven naast de schouw. Let op: geen stoom of spatwater (hoog, opening onderaan tegen condens), enkele cm afstand van de schouw (warm bij branden), na de montage RSSI in `/advanced` nakijken (beter dan ±−75 dBm).
- **Sense box** (19/12 gemonteerd) bovenaan de middelste witte stijl van de TV-kast, tegen het plafond. **Bewust gekozen (Filip):** ze meet daar ook of er toestellen aan staan (kachel, TV, audio, TL) via de warmte, het licht richting raam en beweging (PIR). Bij bezetting meet ze dus warmer dan de Proliphix (19/12: DHT 28 °C / 33 %, DS 31 °C tegenover 21 °C). Dat is geen probleem: de kamertemperatuur voor de verwarming komt van de Proliphix, en het **dauwpunt** (de hoeveelheid vocht) verandert nauwelijks met de lokale temperatuur. Het vochtrisico zit in koude, onbewoonde periodes, en dan zijn alle toestellen uit en meet de sense box zoals de kamer. Bij leegstand nakijken of DS en DHT dicht bij elkaar en bij de Proliphix liggen.
- **Na de montage:** in de Sheet de sense box vergelijken met de Proliphix (vóór de montage ±3,5 °C verschil); in `/settings` nakijken of de DS-namen nog kloppen.
- **RGB-strip i.p.v. de oude TL achter de TV-kast (volgende bezoek, idee 19/12):** 12 V RGB-strip (4 draden, gemeenschappelijke +12 V), gestuurd door een **PowerPixel** op de rechterwand in de badkamer, tussen de voeding en de strip aan de overkant van de muur. Data (IO4) via de **OPTIONAL-kabel** ("4 Pixels"), plus GND. Aandachtspunten: (1) IO4 staat zowel op OPTIONAL als op de PIXEL-LINE-header: twee pixels op beide → ze krijgen hetzelfde signaal en gedragen zich allebei als pixel 0. Dus de PowerPixel **na** de testpixel in de ketting (DOUT → DIN), of de testpixel weg en de PowerPixel wordt pixel 0 (= de pixel die op beweging MOV1 reageert). (2) **Gemeenschappelijke GND** tussen de 12 V-voeding en de controller (via de OPTIONAL-kabel), anders hapert het datasignaal. (3) **Vermogen:** een 5050-RGB-strip trekt ±1 A per meter bij wit; de 12 V/2 A-driver van de radio is te krap voor radio + strip → 12 V-voeding van minstens 4–5 A, of eerst het label van de 12 V-uitgang van de Sjalay-combivoeding nakijken. (4) Vier draden (+12 V, R, G, B, liefst 0,75 mm²) door de muur, apart van de sense-boxkabel. (5) PowerPixel met de fix-draad naar 12 V. (6) In `/settings` `pixels_num` verhogen en een naam geven; vermoedelijk geen sketchwijziging. OPTIONAL-pinout (welke ader GND is) nameten.
  - **Voeding strip (19/12):** gerecupereerde adapter van een oude Telenet-hub, LEI MH30-2120250-C5, **12 V / 2,5 A** (30 W, + binnenin). Genoeg voor de strip alleen (2 m 5050 ≤ ±2 A op vol wit, warm gedimd veel minder); radio blijft op zijn eigen 12 V/2 A-driver. Radio + strip samen op één adapter van 2,5 A is te krap op vol wit.
  - **Bediening zonder UI (keuze 19/12):** de strip wordt **pixel 0** = automatisch op beweging (MOV1) en donker (LDR, drempel `ldr_dk2`). In `/settings` **`light_on_min`** zetten (nu 0!), bv. 15 min, en een warme standaardkleur kiezen. Kleur/intensiteit via het kleurvlak op de landingspagina (donkerdere kleur = zwakker licht); lokaal zonder login. **QR-stickertje** bij de TV met `http://192.168.20.10` (werkt op elke telefoon, `ysermonde.local` niet altijd op Android); enkel op de Wi-Fi van het huisje.
- **Shelly Plug op de voeding van de controller** (idee): van op afstand echt herstarten als hij niet meer reageert. Nog te beslissen.
- **Dongle automatisch vinden** via mDNS (`_hwenergy._tcp`), zie OVERDRACHT.
- **Relais (plan B voor verwarming):** spanning op de thermostaatklemmen van de Vaillant nog meten vóór aansluiten.
- **Watermeter:** type en uitleesmethode.

## 7. Checklist volgend verblijf aan zee (opgesteld 19/12)

Details bij elk punt: §6. Wat al klaarligt, staat vermeld.

**Meenemen**
- [ ] **RGB-strip** 12 V 5050, ±2 m, 4 draden (+12 V gemeenschappelijk, R, G, B)
- [ ] **PowerPixel** (TRIO), fix-draad al op 12 V gezet, met TE-connectors
- [ ] **Voeding strip:** LEI MH30-2120250-C5, 12 V / 2,5 A (ligt klaar, gerecupereerd van de Telenet-hub)
- [ ] **Dubbele stekker of korte stekkerdoos met aarding** (Belgisch model) voor de badkamer
- [ ] **Korte RJ45-kabel** voor de OPTIONAL-connector (controller → PowerPixel)
- [ ] **4-aderige kabel 0,75 mm²** voor door de muur (+12 V, R, G, B), lengte nameten
- [ ] Boor + boortje voor het gat, kabelkanaal of clips langs de witte stijl
- [ ] **QR-stickertje** met `http://192.168.20.10`, vooraf afdrukken
- [ ] Multimeter, soldeerbout, krimpkous, Wago's, tie-wraps
- [ ] Optioneel, voor de Proliphix: 24 V DC-adapter ≥ 1 A (bv. Mean Well GST25E24), DC-bus + stekker 5,5/2,1 mm, elko 470–1000 µF / ≥ 35 V
- [ ] Langs de Sjalay? Dan de 12 V + 5 V-combivoeding meebrengen (radio + controller) en daar een nieuwe 5 V ≥ 2 A-adapter achterlaten

**Ter plaatse**
- [ ] OPTIONAL-pinout meten: welke ader is GND, welke "4 Pixels"
- [ ] TL achter de TV-kast weghalen, strip monteren, 4 draden door de muur
- [ ] PowerPixel op de rechterwand in de badkamer; GND van de 12 V-voeding verbinden met GND van de controller
- [ ] Testpixel weg, PowerPixel wordt pixel 0 (of erachter in de ketting)
- [ ] `/settings`: aantal pixels en naam, **`light_on_min`** (bv. 15 min), warme standaardkleur
- [ ] 's Avonds testen: gaat de strip aan bij beweging in het donker? Zo niet: `ldr_dk2` bijstellen
- [ ] Radio weer aansluiten (eigen 12 V-driver)
- [ ] QR-sticker bij de TV kleven, testen met een Android- en een iPhone-telefoon
- [ ] P1: vermogen van de strip aflezen (TL was 76 W)
- [ ] Als de Proliphix nog vastliep: splitsing van zijn voeding vernieuwen (PROLIPHIX §13b), herstartteller noteren
- [ ] Bij aankomst (huisje was leeg): sense box DS en DHT vergelijken met de Proliphix
- [ ] Sheet: kolom "Reset" de dagen erna (geen BO)
- [ ] Config exporteren en (gemaskeerd) in `bin/` zetten; het doc voor Pieter bijwerken als er iets veranderde

