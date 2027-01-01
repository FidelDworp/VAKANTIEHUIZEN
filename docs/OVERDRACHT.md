# Overdracht — Vakantiehuizen-controller

*Om een nieuw gesprek met Claude te starten. Stand 12/12/2026 — Filip Delannoy (FiDel), Zarlardinge (BE).*

Repo **FidelDworp/VAKANTIEHUIZEN** (vroeger SJALAY-YSERMONDE): één ESP32-C6-sketch voor de vakantiehuizen **Sjalay** (Recht) en **Ysermonde** (Nieuwpoort). Overzicht en instellingen per huis: [README](../README.md).

## 1. Werkwijze

- Nederlands. **Nooit een sketch of script schrijven zonder GO van Filip**: eerst een voorstel, dan vragen.
- Eén stap per versie, daarna een testperiode (±24–48 u in de Sheet nakijken).
- **Versienummers tellen gewoon door** (v1.19, v1.20, …; script v1.6, v1.7, …): **geen letterversies** meer (afspraak 3/12). Elke wijziging = het volgende nummer.
- Bij elke sketchwijziging: kopregel en `VH_VERSION`, [VERSIEGESCHIEDENIS](VERSIEGESCHIEDENIS.md), betrokken docs. Claude compileert en zet de `.bin` in `bin/` (huidige + één terugvalversie) en ook `…_VOLLEDIG.bin` van de huidige versie (merged image tot het einde van de firmware, voor een nieuw bord via de browser). Filip compileert ook lokaal als controle.
- Alles via OTA (`/update`). `/json`-sleutels en bedieningsadressen niet wijzigen zonder akkoord.
- **Flashen: bij elke nieuwe versie twee ingevulde Terminal-commando's** (FiDel 26/12, geldt voor alle Zarlar-projecten): downloaden van GitHub met `ls -l` en de verwachte grootte, daarna `curl -H "Expect:" … /update` met het juiste IP. Vorm: [ZARLAR_OVERDRACHT §1](https://github.com/FidelDworp/Zarlardinge-Home-Automation/blob/main/docs/ZARLAR_OVERDRACHT.md).
- **Nieuwe NVS-sleutel:** meteen een regel in `CFG_LABELS` (label + type voor export en terugzetten, op de plaats van `/settings`).
- Docs in `docs/`, firmware in `bin/`, configbestanden in `bin/` naast de firmware (per controller het laatste, na elke wijziging in `/settings` opnieuw downloaden). .ino/.md niet in de chat tonen tenzij gevraagd; rechtstreeks op GitHub bijwerken. Commando's voor de Mac kant-en-klaar geven.
- **Publieke repo:** geen Wi-Fi-gegevens, wachtwoorden, publieke IP-adressen of klantgegevens.
- Overkoepelende afspraken: [ZARLAR_OVERDRACHT](https://github.com/FidelDworp/Zarlardinge-Home-Automation/blob/main/docs/ZARLAR_OVERDRACHT.md).

## 2. Stand

| | Sjalay | Ysermonde |
|---|---|---|
| Firmware | **v1.24** (14/12) | **v1.24** (14/12; **geïnstalleerd in Ysermonde 18/12**, `192.168.20.10`) |
| Stabiliteit | v1.14: 44 u zonder herstart; v1.14d: eerste rijen OK | 24 u zonder herstart (26→27/11) |
| Bijzonder | 5 DS18B20's (tabel in [SJALAY §B5](SJALAY.md#b5-ds18b20-sensoren-vanaf-11122026)); DHT22 loopt af en toe vast (laatst 11/12 23:37, RJ45 herplugd 12/12 09:42), zie SJALAY §B4; Raspberry Pi = Tailscale subnet router (SJALAY §B2) | **verwarming via Proliphix** (v1.18, [PROLIPHIX](PROLIPHIX.md)); RoomSense aangesloten (DS, DHT, LDR, PIR); netwerk al op 192.168.20.x (30/11) |

**Sheet:** `*R-VAKANTIEHUIZEN_Log`, Apps Script **v1.9 actief** (11/12), beide huizen elke 5 min. Claude kan de Sheet lezen via de Google-koppeling (v1.9: kolom B = huis, C = kamertemp, BJ = reset-reden, BK = boots, BL = POST-fouten).

**Gesprek 9–12/12 (bezoek Sjalay):**
- Script v1.9 + sketch v1.22 (kolommen essentie eerst) en **v1.23** (DS-namen/-rollen aan het adres) op beide borden; configs in `bin/` (11/12, Wi-Fi-naam en publiek IP gemaskeerd).
- **Les DS18B20:** namen/rollen hingen aan het volgnummer; herscan nummerde opnieuw → verwisseld (opgelost in v1.23). Herbenoemen enkel op adres, nooit op gevoel (zie SJALAY §B5).
- **Les OTA:** op 11/12 per vergissing de VAKANTIEHUIZEN-bin op de **B&B** (ROOM-controller, `192.168.0.75`) gezet → AP-modus, offline. Herstel thuis via USB met de Arduino IDE (to-do 2a in de ROOM-overdracht). Daarom de **OTA-controle op de juiste sketch** (nu gepland als v1.30).
- **Les NVS (18/12):** deze sketch opent NVS per gebruik (`preferences.begin`/`end`). Een `put…` buiten zo'n blok mislukt **zonder melding** (v1.25 → fix v1.29). Nieuwe NVS-schrijfacties altijd met eigen begin/end, en controleren via de config-export.
- **Les buffers (18/12):** `snprintf` in een te kleine buffer kapt stil af (v1.25: `plx_nt` 1380 → 13, "0:13"; fix v1.27). Bij meerdere `/json`-sleutels in één buffer de lengte narekenen of apart wegschrijven.
- **Open:** (1) ~~rijen vóór 10/12 verdwenen~~ → door Filip zelf gewist (12/12), minder ballast voor de grafieken. (2) Teller **POST-fouten** loopt bij beide controllers op (Sjalay 0 → 61 in één nacht): af en toe gaat een rij verloren; nog te onderzoeken.
- Ysermonde: geïnstalleerd 18/12 (`192.168.20.10`, P1 + Proliphix lokaal, port forward 8080 getest). Montage 19/12, zie YSERMONDE §6.

**Gesprek afgesloten 28/11:** Sjalay op v1.17 (terugzetten getest), Ysermonde-bord op v1.16 (v1.17 mag erop), configbestanden in `bin/`, `docs/CONTROLLER_VERVANGEN.md` (browserflash nog niet getest met een reservebord). Dezelfde functies (config bewaren/terugzetten, netwerklessen, vervangprocedure) zitten in de ROOM-sketch v3.12/v3.13 (repo ESP32C6_ROOMS).

## 3. Planning

| Versie | Inhoud | Status |
|---|---|---|
| **v1.15** | **Login en beveiliging** voor port forwarding (TECHNIEK §10) | 27/11 op het Ysermonde-bord: login werkt op het eigen netwerk; van buitenaf getest 18/12 (YSERMONDE §4) |
| v1.16 | **Config-export** `/config.json` (zie §3b) | 28/11 in beide huizen, configbestanden in `bin/` |
| v1.17 | **Config terugzetten** (`/settings` → Terugzetten) | 28/11 getest op de Sjalay (lampnaam hersteld) |
| **v1.18** | **Proliphix-koppeling Ysermonde**: verwarming bedienen via de web-API van de thermostaat i.p.v. relais ([PROLIPHIX](PROLIPHIX.md)) | ✅ 29/11 getest (setpoint 14 °C en terug naar schema werken) |
| **v1.18b** | **Orde in `/advanced`**: blok Verwarming (bediening), blok Metingen (alle sensoren: temp, vocht, status), diagnose onderaan | ✅ 29/11 getest op Ysermonde-bord |
| **v1.18c** | **Proliphix-details** in `/advanced` (klok, alarmen, branduren, weekschema) + **OTA-beveiliging** | 29/11 geschreven; test |
| **v1.18d** | **Hold, alarmen wissen, klok gelijkzetten** in `/advanced` | 29/11 geschreven; test |
| **v1.18e** | **Verhuurperiodes** (special days) en branduren op 0, in `/advanced` | 29/11 geschreven; test |
| **v1.18f** | **Branduren** naar de Sheet + **waarschuwingsmails** (Apps Script v1.4) | 29/11 geschreven; script plakken; test |
| **v1.18g** | **DS-kamersensor** naar de Sheet (`dsk`, kolom BM, enkel met Proliphix) + Apps Script v1.4a | 3/12 geschreven; test |
| **v1.18h** | `/json` in dezelfde groepsvolgorde als de Sheet + Apps Script v1.5 (kolommen per soort, `herschikKolommen()`) | 3/12 geschreven; test |
| **v1.19** | **Branduren-teller** (relais 1 of 2) met knop op 0; `/json` `bu` + Apps Script v1.6 (opkuis, menu) | 3/12 geschreven; test |
| **v1.20** | **Proliphix-uptime juist lezen** (`u:mm:ss`): einde van de valse mails "Proliphix is herstart" | 6/12 geschreven; test |
| **v1.21** | **Verbruik lampen** via de Shelly's (W en kWh per lamp, `pw`/`kwh`) + Apps Script v1.8 | 6/12 geschreven; test |
| **v1.24** | DHT22-uitval (dauwpunt verouderd na 15 min), POST 10 s + teller "te laat", Proliphix-herstarts in NVS (geen mail), offline-mail na 10 min + Apps Script v1.10 (mail DHT22 uitgevallen) | 14/12 geschreven; eerst script, dan OTA |
| **v1.22** | `/json` in de nieuwe Sheet-volgorde (essentie eerst), `x` weg, DS-rollen **CV-aanvoer** / **SWW-aanvoer** + Apps Script v1.9 | 11/12 geschreven; eerst script, dan OTA; test |
| **v1.23** | **DS18B20-namen en -rollen aan het adres** (herscan behoudt nummers, ontbrekende blijven staan, vergeten; adres + temp in `/settings`; terugzetten op adres) | 11/12 geschreven; test |
| **v1.25** | **Landingspagina taalloos:** energiekaart (vermogen in kleur, gasvlam, vandaag/gisteren per datum) + symbolen-schemaregel Proliphix | 18/12 geschreven; OTA + test (vooral Ysermonde) |
| **v1.26** | Schemaregel Proliphix **in de verwarmingskaart** + decimale komma | 18/12 geschreven; OTA + test |
| **v1.27** | Fix: begintijd volgend schemablok werd afgekapt (0:13 i.p.v. 23:00) | 18/12 geschreven; OTA + test |
| **v1.28** | Symbolen in `/advanced` (weekschema, groepstitels, bed, pixel 0-modus) | 18/12 geschreven; OTA + test |
| **v1.29** | Fix: verbruik per dag in NVS bewaren (begin/end) | 18/12 geschreven; OTA; controle: `en_day` e.a. in de config-export |
| **v1.30** | **Vorstbeveiliging op alle sensoren**, altijd actief: grens in `/settings` (standaard 2 °C), aan onder de grens, uit als alle sensoren ≥ grens + 1 °C; relais 1 of Proliphix-setpoint | 1/1/2027 geschreven; OTA beide huizen; test |
| v1.31 | OTA-controle op de juiste sketch (herkenningstekst in de bin), ook in de ROOM-sketch | na GO |
| v1.32 | SCD41: CO2 tonen en loggen (key `H`) | later |
| v1.33 | SCD41 als reserve voor vocht/dauwpunt (key `I`) | na v1.32 |
| later | Watermeter Ysermonde (`wa`–`wc`) | methode nog te bekijken |

## 3b. Plan config-export (beslist 28/11)

Doel: bij een defecte controller de vervanger snel en juist instellen (Shelly-IP's, DS18B20-rollen, pixelnamen, setpoints, drempels…).
- **`GET /config.json`** (admin, achter login): overloopt **automatisch alle sleutels** van de NVS-naamruimte `sjalay-cfg` met `nvs_entry_find` (zelfde techniek als de NVS-regel op `/advanced`) en schrijft ze met hun type uit: `{"room":…,"version":…,"date":…,"nvs":{"sleutel":waarde,…}}`. Geen code per instelling: nieuwe instellingen komen er vanzelf in.
- **Geheimen weggelaten** (Wi-Fi-wachtwoord, login-wachtwoord → `"***"`), zodat het bestand veilig in de repo kan.
- Als **download** (`<room>_config_<datum>.json`); knop "Config downloaden" op `/settings`.
- **Terugzetten** sinds v1.17 (`/settings` → Terugzetten, met voorbeeld en bevestiging).
- **Geen Google Sheet** (config verandert zelden).
- Gewicht: ±60 regels, 1–2 KB flash, geen extra RAM (gestreamd).
- Bewaren in de repo: in `bin/` naast de firmware, per controller het laatste bestand. Regel: na elke wijziging in `/settings` de config downloaden.
- Zelfde code ook voor de ROOM-sketch (overdracht in de esp32c6_rooms-repo).

**Kleine punten** (meenemen in een volgende versie, telkens na GO):
- Lege cel in plaats van 0,0 als er geen kamertemperatuur is.
- Optie in `/settings` om IO19 als PIR (MOV2) te gebruiken in plaats van relais 3.
- P1-velden nakijken op de eerste echte data van de dongle.
- **Dongle automatisch vinden via mDNS** (`_hwenergy._tcp`): de HomeWizard-dongle kan geen vast IP krijgen en de Telenet-modem kan geen adres reserveren, dus zijn DHCP-adres kan wijzigen. Voorstel: P1-IP leeg of "auto" → de controller zoekt hem zelf (zoals Homey). Na GO.
- Grafiektabbladen in de Sheet naar de nieuwe kolommen (Claude kan een functie schrijven die ze opnieuw maakt).

## 4. Open punten per huis

- **Ysermonde:** ingebruikname afgerond 18/12 ✅. Adressen en port forwarding: [YSERMONDE §4](YSERMONDE.md#4-netwerk-stand-1812); problemen: §5; montage en open punten: §6.
- **Sjalay:** volgend bezoek volgens [SJALAY §B4](SJALAY.md#b4-openstaande-punten-ter-plaatse): **netwerkkabel voor de Pi**, **reserve-DHT22**, Shelly Plug, meten, zwaardere voeding, CV AAN-kant testen, SCD41, DS18B20's afwerken.
- **Apple Home of Google Home (als het er ooit komt):** elk element als **apart toestel met eigen naam**, niet als onderdeel van één samengesteld toestel (afspraak FiDel 9/12, Zarlar).

## 5. Voor Claude

- Compileren in de sessie: arduino-cli, core 3.3.12, FQBN `esp32:esp32:esp32c6:CDCOnBoot=default,FlashSize=16M,PartitionScheme=custom`. Na een nieuwe container (12/12): downloads.arduino.cc is geblokkeerd → arduino-cli van GitHub-releases, core 3.3.12 met `git clone -b 3.3.12` in `user/hardware/espressif/esp32` + `tools/get.py` (template ingekort tot esp32-arduino-libs, riscv32-esp-elf-gcc, esptool_py), bibliotheken met `git clone` in `user/libraries`, lege ctags (`tools.ctags.path`); FQBN dan `espressif:esp32:esp32c6:…`. Geen ctags in de sessie: na een wijziging nakijken of een nieuw type als functieparameter vóór de eerste functie staat (zie TECHNIEK §11).
- Een crash analyseren: backtrace uit de seriële monitor + het `.elf` van de build die op het bord staat, met `riscv32-esp-elf-addr2line -pfiaC -e <elf> <adressen>`.
