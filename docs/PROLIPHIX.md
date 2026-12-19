# Proliphix-koppeling (Ysermonde) — plan v1.18

*Plan 29/11/2026. Terminal-test geslaagd 29/11 (§6). **Geïmplementeerd in v1.18** (29/11), **getest 29/11 met v1.18b:** schuiver 14 °C → Proliphix op 14 °C; "terug naar schema" → terug 5 °C.*

## 1. Idee

De **Proliphix NT10e blijft de thermostaat**: hij meet, regelt de Vaillant met zijn eigen relais, houdt de vorstbeveiliging en blijft zijn eigen weekschema's volgen, zoals nu.
De controller is de **afstandsbediening en het logboek**, zoals de Shelly's in de Sjalay: hij stuurt webverzoeken naar de Proliphix.

- Valt de controller of het netwerk uit, dan regelt de Proliphix gewoon verder.
- Er is geen relais en geen leiding naar de Vaillant nodig. De relaismodule met optocoupler blijft plan B.

## 2. De API (Proliphix PDP API R1.11, NT-reeks)

- **Lezen:** `POST /get` met `OID4.1.13=&OID4.1.5=&...`. Het antwoord is `OID4.1.13=684&OID4.1.5=680&`.
- **Schrijven:** `POST /pdp` met `OID4.1.5=680&submit=Submit`. `submit=Submit` moet als laatste staan, zonder `&` erachter.
- **Login:** HTTP **Basic** met de admin-gebruiker en het wachtwoord van de Proliphix.
  - 20 minuten na de laatste geslaagde toegang antwoordt hij één keer **401**, ook met de juiste login. Dan stuur je het verzoek gewoon opnieuw.
- **Temperaturen zijn altijd in tiende graden Fahrenheit**, ook als het scherm Celsius toont.
  - `°C = (waarde/10 − 32) / 1,8`
  - `waarde = round(°C × 18 + 320)`
- **Hoe vaak:** hoogstens ongeveer **1 verzoek per minuut** voortdurend. Anders lijdt de regeling eronder. Na een schrijfactie wacht je ≥ 1 s voor je opnieuw leest.
- **Fouten:** `OIDx=FAILED5/6/8` (ongeldige OID of alleen-lezen), of "Please try again" als de webserver bezet is.

### Gebruikte OID's

| OID | Naam | Lezen/schrijven | Betekenis |
|---|---|---|---|
| 4.1.13 | thermAverageTemp | lezen | kamertemperatuur (tiende °F) |
| 4.1.5 | thermSetbackHeat | lezen/schrijven | huidig verwarmings-setpoint (tiende °F; doc: 450–950 = 7,2–35 °C, maar de NT10e in Ysermonde staat op **410 = 5 °C**, lager kan dus) |
| 4.1.2 | thermHvacState | lezen | 2 = uit, **3 = verwarmt**, 1/8/9 = tussentoestand |
| 4.1.9 | thermSetbackStatus | lezen/schrijven | 1 = **Normaal** (schema), 2 = **Hold** (schema uit), 3 = **Override** (tot het volgende schemablok) |
| 4.1.1 | thermHvacMode | lezen | 1 = Off, 2 = Heat, … (**wordt nooit geschreven**, zie §4) |
| 2.1.1 | systemUptime | lezen | uptime: op deze firmware **`u:mm:ss`** (bv. `3:56:07`), **niet** seconden zoals de API zegt (test 6/12; vanaf v1.20 juist gelezen) |
| 4.1.12 | thermActivePeriod | lezen | 1–4 = schemablok ochtend/dag/avond/nacht, 5 = Hold, 6 = Override |

## 3. Hoe overrulen werkt (zoals FiDel wil)

- **Setpoint zetten** (4.1.5) = een **override**. De Proliphix zet zelf de status op 3 en **keert bij het volgende schemablok vanzelf terug naar zijn schema**. Zo blijven de schema's en de vorstbeveiliging gewoon werken.
- **"Terug naar schema"** = 4.1.9 = 1 schrijven. Dit maakt de override onmiddellijk ongedaan.
- **Hold** (4.1.9 = 2) houdt het setpoint vast tot iemand het loslaat, bv. voor een week verhuur. Dit is een optie voor later, niet in v1.18.

## 4. Veiligheid

- De controller zet de Proliphix **nooit op Off** (4.1.1). Dan valt de vorstbeveiliging weg.
- Het setpoint blijft binnen `heat_min` … `HEATING_SETPOINT_MAX` (30 °C).
- De Proliphix-login staat in `/settings` als **geheim**: `***` in de config-export, net als de andere wachtwoorden.
- De controller praat **lokaal** met `192.168.20.30`, nooit via het publieke IP.
- Zodra dit werkt: de port forwarding van de Proliphix **mag blijven** (FiDel wil van thuis aan de webinterface), maar met een **sterk nieuw wachtwoord** (ook in `/settings` van de controller); liefst een andere externe poort dan 80 (minder aanvallen door bots). Later beter: Tailscale in Ysermonde (zie hieronder) en dan de port forwarding dicht. Al de rest kan dan via de controller, met zijn betere login (v1.15).

## 5. Wat er in de sketch verandert (v1.18)

**Instellingen** (`/settings`, nieuw blok "Thermostaat"):

| Sleutel | Inhoud | Standaard |
|---|---|---|
| `heat_via` | Verwarming via: **Proliphix** / Relais 1 | Proliphix; maar **zonder `plx_ip` regelt relais 1** (de Sjalay verandert dus niet) |
| `plx_ip` | IP:poort van de Proliphix | leeg (Ysermonde: `192.168.20.30`, poort bevestigen) |
| `plx_user` | gebruiker | `admin` |
| `plx_pass` | wachtwoord (geheim) | leeg |

**Werking als `plx_on` aan staat:**
- **Elke 60 s één leesverzoek** (5 OID's tegelijk) vanuit `loop()`. Nooit vanuit een webhandler, want de async webserver mag niet blokkeren. Time-out 3 s, en bij 401 één keer opnieuw.
- **De relaisregeling staat stil.** Het relais blijft in rust, en `heating_on` = Proliphix verwarmt (4.1.2 = 3). Zo blijven de duty-cyclus, `/json` en de Sheet-kolom "verwarming" gewoon werken.
- **De schuifbalk 🔥 op de landingspagina** stuurt een setpoint naar de Proliphix (override). Het verzoek gaat in een wachtrij en wordt in `loop()` verstuurd; daarna wordt meteen opnieuw gelezen.
- **Landingspagina:** Proliphix-temperatuur, setpoint, 🔥 verwarmt ja/nee, en de status **Schema / Override / Hold**, met een knop "Terug naar schema".
- **Geen antwoord:** dan staat er "Proliphix onbereikbaar" en worden de laatste waarden grijs. De Proliphix regelt intussen zelf verder.

**`/json` en Sheet (zoals gebouwd):** met Proliphix is `d` (Temp1) de Proliphix-temperatuur (null als ouder dan 3 min), `b` (HEAT) = Proliphix verwarmt, `y` (Set) = Proliphix-setpoint. De Sheet hoeft dus niet te veranderen. Extra sleutels: `plx_ok` (0/1), `plx_t`, `plx_sp` (°C), `plx_st` (1 schema, 2 hold, 3 override), `plx_md` (modus), `plx_tx` (statustekst). DHT22/DS18B20 van de controller blijven in hun eigen kolommen.

**/advanced:** een rij "Proliphix" met de laatste geslaagde leesactie en het aantal fouten.

## 6. Test vóór de code (Terminal op de Mac)

Vervang `PUBLIEK_IP`, `GEBRUIKER` en `WACHTWOORD`. **Bewaar ze nergens in de repo.**

```bash
curl -s -u 'GEBRUIKER:WACHTWOORD' --data 'OID4.1.13=&OID4.1.5=&OID4.1.2=&OID4.1.9=&OID4.1.1=&OID4.1.12=' http://PUBLIEK_IP/get; echo
```

Verwacht antwoord, bijvoorbeeld: `OID4.1.13=684&OID4.1.5=680&OID4.1.2=2&OID4.1.9=1&OID4.1.1=2&OID4.1.12=2&`. Hier betekent 684 = 20,2 °C.

- Lezen verandert niets aan de thermostaat.
- Basic-login over het internet is niet versleuteld. Nog een reden om die port forwarding later te sluiten.
- **Geen aanhalingstekens** rond `GEBRUIKER:WACHTWOORD` als het wachtwoord enkel letters/cijfers bevat. Een Mac maakt soms "slimme" krulletjes (‘ ’ ” ) en die ziet curl als deel van de login → 401. Blijft Terminal hangen op `dquote>`: Ctrl-C.

**Resultaat 29/11** (Ysermonde, van buitenaf, poort 80): `OID4.1.13=518&OID4.1.5=410&OID4.1.2=2&OID4.1.9=1&OID4.1.1=2&OID4.1.12=2&` = 11,0 °C, setpoint 5,0 °C, verwarmt niet, status Normaal (schema), modus Heat, schemablok Dag. De OID's werken dus op deze firmware.

## 8. Testen (v1.18)

1. OTA `bin/…_v1.18.ino.bin` op het Ysermonde-bord.
2. `/settings`: Verwarming via **Proliphix**, IP, gebruiker, wachtwoord → Opslaan.
   - **Thuis** (bord in Zarlardinge): het **publieke IP** van Ysermonde (poort 80 staat open). Lezen en setpoint werken dan over het internet.
   - ⚠️ **Zolang het publieke IP ingevuld staat: geen configbestand exporteren naar de repo** (het IP staat dan in het bestand). Na de test, of vóór vertrek: IP vervangen door `192.168.20.30`.
   - **Ter plaatse:** `192.168.20.30` (zie YSERMONDE §4).
3. `/advanced` → rij **Proliphix**: "volgt schema", OK-teller loopt elke minuut op. Landingspagina: temperatuur = die van de Proliphix.
4. Schuiver op bv. 8 °C → na een paar s "tijdelijk aangepast" + knop "terug naar schema"; op de Proliphix-webpagina staat het setpoint ook op 8 °C (Override).
5. **Terug naar schema** → status "volgt schema", setpoint terug op dat van het schema (5 °C).
6. Sheet: rij Ysermonde met Temp1 = Proliphix-temperatuur en Set = Proliphix-setpoint.

## 9. Plan uitbreidingen (beslist 29/11, na de test van v1.18)

**Principe (FiDel):** zoveel mogelijk van de API uittesten in `/advanced` en `/settings` (achter login, niet voor huurders). Naar `/json` en de Sheet gaan enkel de **branduren**; al de rest blijft lokaal in de webpagina. **Waarschuwingsmail** voor belangrijke of gevaarlijke gebeurtenissen.

**Belasting:** de minuutlezing blijft één verzoek; de branduren gaan daar gewoon bij. Waarden die zelden veranderen (naam, model, schema, alarmen, klok) leest de controller in een **apart verzoek om het uur**, en meteen bij een druk op **Vernieuwen** in `/advanced`.

| Stap | Inhoud |
|---|---|
| v1.18b | (tussengeschoven) orde in `/advanced`: blok Metingen met alle sensoren, diagnose onderaan |
| **v1.18c** ✅ geschreven 29/11 (+ OTA-beveiliging) | `/advanced`, blok **Proliphix-details** (alleen lezen): naam (1.2), model (2.7.1), uptime (2.1.1, herstart = stroomonderbreking?), klok (2.5.1, verschil met de klok van de browser), modus (4.1.1), toestand (4.1.2), ventilator (4.1.4), schemastatus (4.1.9), actieve periode (4.1.12), dagtype In/Out/Away (4.1.11), sensoren (4.3.2.1-3 + toestand 4.3.6), alarmen (1.13.2.1-3: laag / hoog / filter), **branduren** (4.5.1) + laatste reset (4.5.6), **weekschema** als tabel: dagtype per weekdag (4.4.3.2.1-7), per dagtype × periode begintijd (4.4.1.3.c.p) en verwarmingstemperatuur (4.4.1.4.c.p). Knop Vernieuwen. |
| v1.18d ✅ geschreven 29/11 | Bediening in `/advanced`: **Hold** (4.1.9 = 2) aan/uit naast "terug naar schema"; **alarm wissen** (4.2.11 / 4.2.13 / 4.2.9 = 3); **klok gelijkzetten** (2.5.1 is R/W volgens de API: seconden sinds 1/1/1970; de tijd komt van de browser, want de controller heeft geen NTP meer). **Test 29/11:** de Proliphix bewaart **lokale tijd** (2.5.1 gelezen als UTC = zijn getoonde tijd) en liep **±14 min achter** (20:56 i.p.v. 21:10). Bij het gelijkzetten dus browsertijd + UTC-offset van de browser sturen (`Date.now()/1000 - getTimezoneOffset()*60`). Nooit modus Off. |
| v1.18e ✅ geschreven 29/11 | **Verhuurperiodes** (special days 4.4.4.f.k: dag, maand, jaar, duur, dagtype; 20 vakjes) bekijken/toevoegen/verwijderen; branduren (4.5.1) op 0. |
| v1.18f ✅ geschreven 29/11 | `/json`: **branduren** (`plx_bu`, minuten, teller) en een alarmcode voor de mail (`plx_al`, bits: geen antwoord > 1 u, laag-temperatuuralarm, Proliphix op Off, klok fout, herstart). Apps Script **v1.4**: kolom "Branduren", mail bij een nieuwe alarmbit (per huis, zoals het vorstalarm), klok > 10 min fout (via `plx_ck`), **hold > 3 dagen: herinnering elke dag** (bit 32). |
| later, optioneel | **Weekschema aanpassen** vanuit `/settings` (temperatuur per periode; begintijden). Pas na v1.18c, met bevestiging, want het wijzigt de Proliphix blijvend. |

Niet bruikbaar met de NT10e: vochtigheid (NT150), externe sensoren (enkel met opzetsensor), koeling en ventilatorschema.

## 10. Vaststellingen op de webpagina (29/11)

- Toestel **"Brik5"**, NT10e, **SW 3.0.5 / HW H.03**, schaal Celsius.
- **Alarmen staan allemaal op Disabled** (Low Temp Limit, High Temp Limit, Filter Reminder). Voor de waarschuwingsmail (v1.18e) **Low Temp Limit** inschakelen, bv. 4 °C.
- **Klok:** het invulveld "Set Date and Time" toont de tijd van de browser in Belgisch formaat (`dd-mm-jjjj, uu:mm:ss`); de Proliphix verwacht vermoedelijk een Amerikaans formaat, vandaar het gesukkel. Via de API (2.5.1, seconden) speelt het formaat geen rol.
- **"US DST" staat aangevinkt:** de Proliphix verspringt dan volgens de **Amerikaanse** regels (2e zondag maart, 1e zondag november) i.p.v. de Europese (laatste zondag maart en oktober). Een paar weken per jaar loopt hij dan een uur verkeerd. Plan: US DST **uitvinken** en de controller de klok laten gelijkzetten (v1.18d), ook bij zomer-/wintertijd.
- **Aangepast 29/11:** **US DST uit**, **Low Temp Limit 4 °C** aan (bewaard). High Temp Limit en Filter Reminder blijven uit.
- **Webformulier General Settings:** het datumveld wordt altijd mee verstuurd en in Belgisch formaat geweigerd ("verkeerd formaat"), waardoor het hele formulier niet bewaard wordt. Omweg: vóór Submit het datumveld in Amerikaans formaat zetten (`11/29/2026, 21:25:00`), "Set Thermostat Time" uitgevinkt. De keuzelijst voor de alarmgrenzen loopt van 93 tot −34,5 °C (volledig bereik, per 0,5). US DST en alarmgrenzen hebben **geen OID** in de API: enkel via deze pagina.
- **Klok via de API gelijkgezet (29/11, 21:20):** `POST /pdp` met `OID2.5.1=<unix-tijd + 3600>&submit=Submit` werkt; de Proliphix antwoordt met de geschreven waarde (`OID2.5.1=1795987216&`). Schrijven via de API is daarmee ook bevestigd.

## 11. Toegang van thuis tot de Proliphix-webpagina (beslist 29/11)

FiDel wil de webinterface van de Proliphix van thuis kunnen blijven gebruiken. Dus:
- **Nu:** port forwarding blijft, maar met een **sterk wachtwoord** (het oude was zwak en kwam in een chat en de Terminal-geschiedenis terecht). Eventueel een andere externe poort dan 80. Risico dat blijft: oude firmware, onversleutelde login. Wordt er toch aan geprutst (Off, laag setpoint), dan mailt Apps Script v1.4 (Off, laag-temperatuuralarm).
- **Later, beter:** **Tailscale in Ysermonde**, zoals de Raspberry Pi in de Sjalay (subnet router voor `192.168.20.0/24`). Dan is `http://192.168.20.30/` (en de controller) van overal bereikbaar, versleuteld, zonder port forwarding. Kan met een RPi, of met een toestel dat toch altijd aanstaat en Tailscale als subnet router ondersteunt (bv. een Apple TV). Daarna de port forwarding dicht.

## 12. Les: netwerk omschakelen van op afstand (30/11) — gelukt

Ysermonde is **van op afstand omgeschakeld naar `192.168.20.x`** (30/11, ±16:15–17:10):
1. Proliphix → Network Settings: **Static** `192.168.20.30` / `255.255.255.0` / gw `192.168.20.1` (HTTP Port **80** laten, Inbound Port 8081 en Broadcast 9763 niet aanraken, Access Filter "Local Subnet" **uit**) → Submit.
2. Modem (Mijn Telenet → Netwerk): LAN-subnet `192.168.20.1`.
3. Port forwarding: `192.168.20.30`, extern **8090**–8090, intern 80 (tweede vakje grijs = automatisch), TCP, aan.
4. Test: `curl -v -m 10 http://<publiek IP>:8090/` → HTML = OK.

**Lessen:**
- De Proliphix heeft **een paar minuten nodig** om zijn nieuwe adres over te nemen (eerste tests: timeout).
- De lijst **"Verbonden toestellen" van Telenet loopt achter**: ze toont het uitgeleende DHCP-adres (`192.168.0.217`) nog lang nadat het toestel een vast IP gebruikt. Niet op vertrouwen; **enkel curl is bewijs**. Daardoor hebben we de modem onnodig even teruggezet.
- Het externe IP bleef hetzelfde.
- Controller thuis: Proliphix IP in `/settings` = `<publiek IP>:8090`; ter plaatse `192.168.20.30`.

## 13. Echte herstarts van de Proliphix (sinds 7/12) — onderzoek

- Na v1.20 (uptime juist gelezen) blijven er mails "Proliphix is herstart" komen: 1–2 per dag, 5 op 11/12, één op 12/12 11:37. **Echt:** op 12/12 15:00 gaf de Proliphix een uptime van 3 u 35 min (herstart ±11:25); de controller kreeg in 17 u 1 077 antwoorden en maar 1 fout (de Proliphix is telkens snel terug). Mails met een kort zinnetje ("… controleer klok en schema …") zijn de **samenvatting van Apple Mail**, niet een ander alarm.
- Mijn Telenet → Modem → Algemeen toont **geen uptime** van de modem (enkel lokaal op de modem zelf).
- **Verdachten:** (1) stroomonderbrekingen; (2) onze polling (1×/min + details elk uur); (3) scans vanaf het internet op poort 8090 (open sinds 30/11).
- **Test 1 (12/12 → 13/12):** Proliphix-IP in `/settings` van het Ysermonde-bord 24 u leeg (geen polling). Daarna terug invullen: eerste detaillezing toont de uptime. > 24 u → polling is de oorzaak; < 24 u → test 2: port forwarding 8090 een dag dicht.
- **Uitslag test 1 (14/12 11:25):** pauze liep ±44 u (12/12 15:07 → 14/12 11:25), uptime bij het opnieuw koppelen **2 u 37 min** → herstart ±08:48 terwijl de controller niet pollde. **Onze polling is niet (de enige) oorzaak.**
- **Beslist 14/12 (Filip):** niet verder zoeken (in Ysermonde geen Tailscale). De Proliphix mag af en toe herstarten: **geen mail meer**, de controller telt de herstarts in NVS (sketch v1.24, `/advanced` → Proliphix-details → Herstarts). Wel mail als hij **langer dan 10 min** niet antwoordt. Test 2 vervalt.
- ~~**Test 2:**~~ Proliphix-IP leeg laten én port forwarding 8090 in Mijn Telenet uitzetten (±24 u). Daarna forward weer aan + IP invullen → uptime > testduur → scans van buitenaf; anders stroom of het toestel zelf (voeding/24 VAC ter plaatse nakijken).

- **19/12 06:55 – ±09:25:** Proliphix onbereikbaar (lokaal én van buitenaf), controller, P1 en modem werkten gewoon; mail "langer dan 10 min onbereikbaar" kwam om 07:01 (v1.24 werkt). De verwarming liep intussen wellicht gewoon verder (gas brandde 07:35–08:30, ochtendblok 07:30). Om ±09:25 vanzelf weer bereikbaar, zonder ingreep. Op hetzelfde moment (06:55) zakte de RSSI van de controller van −57 naar −65 dBm.
- **Nieuwe verdachte: de voeding.** De Proliphix krijgt zijn stroom over de netwerkkabel via een **zelfgemaakte injector** (sinds >20 jaar). Na 15–20 jaar drogen elco's uit (in de adapter of in de Proliphix zelf) → spanningsdips/rimpel → herstarts of vastlopen. Vermoeden, niet bewezen.

### 13b. Voeding NT10e (opgezocht 19/12)

- Oorspronkelijk: Proliphix **EPA-20/EPA-60** (passief aansluitblok + wandadapter) = **24 V DC over de vrije paren blauw + bruin** (klemmen 1 en 2 op de basisplaat), jumper **J3 = In**. Nieuwere gidsen: ook **PoE 802.3af** (48 V), dan J3 = Out.
- Verbruik: 24 V AC 45 mA of 48 V DC 22 mA (±1 W).
- **Vervanging (testen):** gestabiliseerde **24 V DC-adapter ≥ 0,5 A**, bv. Mean Well GST25E24 (24 V, 1,04 A, stekkeradapter) of GST25A24 (tafelmodel). Of een **passieve 24 V PoE-injector** (data + stroom in één kastje, + op blauw / − op bruin). **Eerst de polariteit van de bestaande opstelling meten** en hetzelfde aansluiten.
- Toetsing: zakt de herstartteller in `/advanced` (±4/dag) na de vervanging, dan was het de voeding.
- **Huidige opstelling (gezien 19/12):** adapter **Ohmeron GS2407, 24 V DC / 750 mA**, rechtstreeks op de netwerkkabel gesplitst; de splitsing is **met tape omwikkeld** (>20 jaar oud). Werkt nog, niet geopend.
- **Verdachten bij herstarts/vastlopen, in volgorde:** (1) de **getapete splitsing** (oxidatie/los contact geeft dezelfde symptomen als een slechte voeding); (2) uitgedroogde **elco's** in de adapter (meer rimpel, korte dips); (3) de Proliphix zelf.
- **Verbeterideeën (bij problemen):**
  1. Splitsing vernieuwen: solderen + krimpkous, of een **DC-bus 5,5/2,1 mm** op de kabel, zodat de adapter voortaan zonder knippen te vervangen is.
  2. Adapter vervangen door een nieuwe **24 V DC ≥ 1 A** (bv. Mean Well GST25E24, ±€ 30).
  3. Extra buffer-**elco** bij de splitsing of aan de thermostaatkant: **470–1000 µF, ≥ 35 V, low-ESR**, tussen + en − (streep = min), in krimpkous.
  Advies: 1 + 2 samen; 3 is dan meestal niet nodig. Effect controleren met de herstartteller.

## 7. Nog te weten

- **Poort:** van buitenaf antwoordt de Proliphix op **poort 80** (niet 8081). Lokaal waarschijnlijk ook 80; ter plaatse bevestigen met `http://192.168.20.30/`. Kijk in de modem welke port forwarding er echt naar de Proliphix wijst.
- ~~Antwoordt de firmware met dezelfde OID's?~~ Ja (test 29/11).
- Komt `plx_t` in een nieuwe kolom in de Sheet, of vervangt hij de kamertemperatuur als Ysermonde geen eigen sensor heeft?

Bron: Proliphix "PDP API R1.11" (kopie in github.com/sdague/thermostat.rb, `docs/PDP_API_R1_11.pdf`).
