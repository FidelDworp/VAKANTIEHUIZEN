# Vakantiehuizen-controller

Eén ESP32-C6-controller met **één gedeelde sketch** voor de vakantiehuizen van Filip Delannoy. De controller bedient verwarming, warm water, lampen en sensoren, leest de energiemeters uit en logt alles naar één Google Sheet. De verschillen tussen de huizen zijn **keuzes in `/settings`**, geen aparte sketches.

| Huis | Plaats | In gebruik | Wat de controller doet |
|---|---|---|---|
| **Sjalay** | Recht | sinds oktober 2026 | verwarming (WOLF-ketel), warm water (boiler 155 l), 4 lichtgroepen (Shelly), temperaturen, vorstalarm |
| **Ysermonde** | Nieuwpoort | in voorbereiding (bord draait thuis sinds 26/11/2026) | energiemeter (HomeWizard P1: elektriciteit + gas), later verwarming (Vaillant), lampen en sensoren |

**Stand 27/11/2026:** beide controllers draaien **v1.14d** en loggen elke 5 min naar de Sheet.

---

## Instellingen per huis

Zoals ze nu in `/settings` staan (volledige lijst: de configbestanden in `bin/`, 28/11). Wi-Fi-gegevens, wachtwoorden en het publieke IP-adres staan bewust **niet** in deze publieke repo.

| Instelling (`/settings`) | Sjalay | Ysermonde: nu (thuis, test) | Ysermonde: ter plaatse |
|---|---|---|---|
| Room-naam | `Sjalay` | `Ysermonde` | `Ysermonde` |
| mDNS-naam | `sjalay.local` | `ysermonde.local` | `ysermonde.local` |
| Vast IP | `192.168.50.10` | `192.168.0.90` | `192.168.20.10` (eerst subnet wijzigen, zie [YSERMONDE](docs/YSERMONDE.md)) |
| Router (= DNS 1) · DNS 2 | `192.168.50.1` (4G-router) · 8.8.8.8 | `192.168.0.1` · 8.8.8.8 | `192.168.20.1` · 8.8.8.8 |
| Verwarming aanwezig | **Ja** (relais 1 → WOLF E1) | Ja (relaistest) | **Ja** zodra het relais aan de Vaillant hangt, anders Nee |
| SWW-boiler aanwezig | **Ja** (relais 2 → WOLF SF) | Nee | **Nee** (doorstromer) |
| HomeWizard P1 IP | leeg (geen meter) | `192.168.0.100` (test, antwoordt niet) | adres van de dongle (DHCP, kan geen vast IP) |
| Google Script-URL | gemeenschappelijke URL (zie [TECHNIEK §7](docs/TECHNIEK.md#7-google-sheet-en-apps-script)) | idem | idem |
| Sheets-interval | 5 min | 5 min | 5 min |
| DS18B20-rollen | kamer = "Living" (RoomSense), "Boiler", "Kelder" | 1 sensor (RoomSense) | kamer |
| Minimum setpoints kamer / boiler | 2 / 3 °C | 5 / 10 °C | 5 / 10 °C |
| Dauwpuntmarge · hysterese CV / SWW | 0 °C · 1 / 2 °C | 2 °C · 1 / 5 °C | idem |
| LDR donker-drempel | 25 | 60 | nog te bepalen |
| Pixels / Shelly's | 8 pixels; 0–3 met Shelly S1–S4 (`.11–.14`): Ronde papierlamp, Hoge lamp, Bib kast, Kerstverlichting | 8 pixels (test) | Shelly-stopcontacten (later) |
| Login (v1.15) | leeg (geen login, achter Tailscale) | leeg | **gebruiker + wachtwoord** (vóór de port forwarding), landingspagina van buitenaf: login vragen |
| Toegang van buitenaf | Tailscale via RPi (`192.168.50.2`) | Tailscale thuisnetwerk | port forwarding op de Telenet-modem, **pas na v1.15 (login)** |
| Internet | 4G (TP-Link Archer MR600) | thuis (Telenet) | Telenet (coax) |

---

## Documenten

| Document | Voor wie | Inhoud |
|---|---|---|
| [`docs/SJALAY.md`](docs/SJALAY.md) | familie, huurders, Filip | **Gebruik** (WhatsApp-bericht, thermostaat, app, als iets niet werkt, terugdraaien zonder controller) en **installatie** Sjalay: ketel en relais, netwerk/RPi/Tailscale, voeding, openstaande punten ter plaatse |
| [`docs/CONTROLLER_VERVANGEN.md`](docs/CONTROLLER_VERVANGEN.md) | **Maarten**, iedereen | **Defecte controller vervangen**, stap voor stap, zonder programmeerkennis (firmware via de browser, Wi-Fi instellen, configbestand terugzetten) |
| [`docs/YSERMONDE.md`](docs/YSERMONDE.md) | Filip | Installatie Ysermonde: shield v1.0 en relais, meters en HomeWizard P1, netwerk (lessen + beslissing 192.168.20.x), **checklist vóór vertrek en ter plaatse** |
| [`docs/PROLIPHIX.md`](docs/PROLIPHIX.md) | Filip, Claude | **Plan v1.18:** verwarming Ysermonde bedienen via de web-API van de Proliphix-thermostaat (OID's, werking, veiligheid, Terminal-test) |
| [`docs/EDIMAX.md`](docs/EDIMAX.md) | Filip, Claude | Edimax SP-2101W (koffie, Sjalay): instellen, wifi zonder app, protocol |
| [`docs/TECHNIEK.md`](docs/TECHNIEK.md) | Filip, Claude | Gemeenschappelijke techniek: compileren en OTA, pinnen, pagina's en endpoints, instellingen, regeling, sensoren en robuustheid, `/json`-sleutels, Google Sheet en Apps Script, netwerkregels, geleerde lessen |
| [`docs/OVERDRACHT.md`](docs/OVERDRACHT.md) | Claude (nieuw gesprek) | Werkwijze, huidige stand, planning (v1.15 login → SCD41 → watermeter) en open punten |
| [`docs/VERSIEGESCHIEDENIS.md`](docs/VERSIEGESCHIEDENIS.md) | Filip, Claude | Alle versies van sketch en Apps Script |
| `docs/Verwarming_in_de_Sjalay.pdf` | Filip | Achtergrond verwarming Sjalay |

## Repo

| Map / bestand | Inhoud |
|---|---|
| `ESP32-C6_VAKANTIEHUIZEN_CONTROLLER/` | sketch (`.ino`, versie in `VH_VERSION`) + `partitions.csv` (16 MB); rechtstreeks te openen in de Arduino IDE |
| `bin/` | firmware: **v1.17** via `/update` (en v1.16 als terugval), `…_v1.17_VOLLEDIG.bin` voor een nieuw bord via de browser, plus per controller het laatste **configbestand** (`<room>_config_<datum>.json`, via `/settings` → Downloaden; wachtwoorden als `***`; terugzetten via `/settings` → Terugzetten) |
| `GoogleScript/VAKANTIEHUIZEN_SHEETS_LOGGER.gs` | Apps Script **v1.8** voor de gemeenschappelijke Sheet `*R-VAKANTIEHUIZEN_Log` |
| `docs/` | documentatie (tabel hierboven) |
