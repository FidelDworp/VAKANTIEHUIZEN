# Proliphix-koppeling (Ysermonde) — plan v1.18

*Plan opgemaakt 29/11/2026. Nog geen code: eerst de Terminal-test (§6), dan GO.*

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
| 4.1.5 | thermSetbackHeat | lezen/schrijven | huidig verwarmings-setpoint (tiende °F, 450–950 = 7,2–35 °C) |
| 4.1.2 | thermHvacState | lezen | 2 = uit, **3 = verwarmt**, 1/8/9 = tussentoestand |
| 4.1.9 | thermSetbackStatus | lezen/schrijven | 1 = **Normaal** (schema), 2 = **Hold** (schema uit), 3 = **Override** (tot het volgende schemablok) |
| 4.1.1 | thermHvacMode | lezen | 1 = Off, 2 = Heat, … (**wordt nooit geschreven**, zie §4) |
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
- Zodra dit werkt: de **port forwarding 8081 van de Proliphix sluiten**. Al de rest kan dan via de controller, met zijn betere login (v1.15).

## 5. Wat er in de sketch verandert (v1.18)

**Instellingen** (`/settings`, nieuw blok "Thermostaat"):

| Sleutel | Inhoud | Standaard |
|---|---|---|
| `plx_on` | Verwarming via: Relais / **Proliphix** | Relais (de Sjalay verandert niet) |
| `plx_ip` | IP:poort van de Proliphix | leeg (Ysermonde: `192.168.20.30`, poort bevestigen) |
| `plx_user` | gebruiker | `admin` |
| `plx_pass` | wachtwoord (geheim) | leeg |

**Werking als `plx_on` aan staat:**
- **Elke 60 s één leesverzoek** (5 OID's tegelijk) vanuit `loop()`. Nooit vanuit een webhandler, want de async webserver mag niet blokkeren. Time-out 3 s, en bij 401 één keer opnieuw.
- **De relaisregeling staat stil.** Het relais blijft in rust, en `heating_on` = Proliphix verwarmt (4.1.2 = 3). Zo blijven de duty-cyclus, `/json` en de Sheet-kolom "verwarming" gewoon werken.
- **De schuifbalk 🔥 op de landingspagina** stuurt een setpoint naar de Proliphix (override). Het verzoek gaat in een wachtrij en wordt in `loop()` verstuurd; daarna wordt meteen opnieuw gelezen.
- **Landingspagina:** Proliphix-temperatuur, setpoint, 🔥 verwarmt ja/nee, en de status **Schema / Override / Hold**, met een knop "Terug naar schema".
- **Geen antwoord:** dan staat er "Proliphix onbereikbaar" en worden de laatste waarden grijs. De Proliphix regelt intussen zelf verder.

**Nieuwe `/json`-sleutels:** `plx_t` (°C), `plx_sp` (°C), `plx_st` (1/2/3), `plx_ok` (0/1). Sheet: kolom voor `plx_t`, af te spreken. De eigen sensoren van de controller blijven apart gelogd.

**/advanced:** een rij "Proliphix" met de laatste geslaagde leesactie en het aantal fouten.

## 6. Test vóór de code (Terminal op de Mac)

Vervang `PUBLIEK_IP`, `GEBRUIKER` en `WACHTWOORD`. **Bewaar ze nergens in de repo.**

```bash
curl -s -u 'GEBRUIKER:WACHTWOORD' --data 'OID4.1.13=&OID4.1.5=&OID4.1.2=&OID4.1.9=&OID4.1.1=&OID4.1.12=' http://PUBLIEK_IP:8081/get; echo
```

Verwacht antwoord, bijvoorbeeld: `OID4.1.13=684&OID4.1.5=680&OID4.1.2=2&OID4.1.9=1&OID4.1.1=2&OID4.1.12=2&`. Hier betekent 684 = 20,2 °C.

- Lezen verandert niets aan de thermostaat.
- Basic-login over het internet is niet versleuteld. Dat is nu ook al zo bij de browser via 8081, maar het is nog een reden om die port forwarding later te sluiten.

## 7. Nog te weten

- Op welke **interne poort** luistert de Proliphix? De port forwarding gebruikt 8081, maar lokaal kan dat ook 80 zijn. Ter plaatse: `http://192.168.20.30/` en `http://192.168.20.30:8081/` proberen.
- Antwoordt de firmware van de NT10e met dezelfde OID's? De Terminal-test (§6) toont dat.
- Komt `plx_t` in een nieuwe kolom in de Sheet, of vervangt hij de kamertemperatuur als Ysermonde geen eigen sensor heeft?

Bron: Proliphix "PDP API R1.11" (kopie in github.com/sdague/thermostat.rb, `docs/PDP_API_R1_11.pdf`).
