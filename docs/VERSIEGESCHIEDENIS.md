# Versiegeschiedenis

Sketch `ESP32-C6_VAKANTIEHUIZEN_CONTROLLER` en Apps Script `VAKANTIEHUIZEN_SHEETS_LOGGER.gs`. Nieuwste bovenaan. Oudere details staan in de git-geschiedenis.

## Sketch

### v1.30 (1jan27) — vorstbeveiliging op alle sensoren
- **Altijd actief**, niet uit te schakelen (de dauwpuntbeveiliging blijft wel vrij te kiezen). Grens in `/settings` ("Vorstgrens", 1–10 °C, standaard **2 °C**, NVS `frost_lim`).
- Kijkt naar de **laagste geldige temperatuur** van alle DS18B20's (kamer, kelder, boiler, CV- en SWW-aanvoer), de DHT22 (als die < 5 min geleden mat) en de Proliphix. Sensoren die ontbreken tellen niet mee; zonder enige geldige sensor gebeurt er niets (oud veilig gedrag).
- **Aan** zodra één sensor onder de grens zakt; **uit** zodra alle sensoren minstens **1 °C** boven de grens zitten (kleine band: zuinig, de overshoot doet de rest).
- **Sjalay (relais 1):** verwarming aan, los van setpoint, automatisch/handmatig en dauwpunt, ook als de kamersensor ontbreekt.
- **Ysermonde (Proliphix):** setpoint grens + 5 °C (minstens 5 °C) naar de Proliphix; als zijn schema het terugzet, om de 10 min opnieuw. Na de vorst: terug naar schema.
- Zichtbaar: ❄️ naast de temperatuur op de landingspagina, rij "Vorstbeveiliging" in `/advanced` (laagste temperatuur + sensor), `/json` `fr` (0/1) en `frt` (laagste °C). De Sheet verandert niet.

### v1.29 (18dec26) — verbruik per dag echt bewaard
- Fout uit v1.25: `p1DayTick()` schreef met de globale `preferences` terwijl die gesloten was (de sketch opent NVS per gebruik met begin/end). De schrijfacties mislukten zonder melding: na een herstart begon "vandaag" opnieuw op 0 en was "gisteren" weg. Nu met een eigen `Preferences` + begin/end, zoals de herstartteller van de Proliphix. Gezien doordat `en_*` ontbrak in de config-export.

### v1.28 (18dec26) — symbolen ook in `/advanced`
- **Weekschema Proliphix:** koppen 🌅 Ochtend · ☀️ Dag · 🌆 Avond · 🌙 Nacht; temperaturen als `18°` / `18,5°` (was `18.0 °C`); huidig blok (oranje) krijgt ✋ bij een aanpassing of 🔒 bij hold; het volgende blok krijgt ⏭ (zelfde berekening als de landingspagina). Dagtypes blijven tekst (In/Out/Away).
- **Groepstitels:** 🔥 Verwarming, 🚿 SWW boiler, 💡 Verlichting, ⚡ Energie (P1-meter). 🛏 Bed-modus; pixel 0-modus 🔄 AUTO / ✋ MANUEEL, zoals de knoppen op de landingspagina.

### v1.27 (18dec26) — begintijd volgend schemablok juist
- Fout uit v1.25: `plx_np` en `plx_nt` werden samen in een buffer van 24 tekens geschreven; bij een begintijd van 4 cijfers vielen de laatste cijfers weg (1380 → 13: "0:13" i.p.v. "23:00"). Nu apart. Het blok en het setpoint waren wel juist.

### v1.26 (18dec26) — schemaregel in de verwarmingskaart
- De symboolregel van de Proliphix (v1.25) staat nu **in de verwarmingskaart**, tussen de grote temperatuur en de schuif, in de kaartkleur. Stond eerst los tussen de verwarmings- en de energiekaart.
- Temperaturen op de landingspagina met **decimale komma** (21,2°), zoals de energiekaart.
- **Lezen:** `✋ 21°  ⏭ 0:13 🌙 5°  ↩` = nu met de schuif op 21° gezet; om 0:13 begint het blok nacht met 5° en vervalt de aanpassing; ↩ = meteen terug naar het schema.

### v1.25 (18dec26) — landingspagina taalloos: energiekaart en schemaregel
- **Energiekaart** (enkel met P1): drie kolommen datum | ⚡ stroom | 🔥 gas. Vermogen groot, in kleur (groen < 500 W, oranje < 2000 W, rood daarboven; ook de rand van de ⚡-cirkel). Gasvlam grijs, in kleur met rode rand als de gasstand bij de laatste meterupdate steeg (± elke 5 min; na 8 min zonder nieuwe stand weer grijs). Daaronder vandaag (vet) en gisteren (grijs), met de datum als label. De meterstand verdwijnt van de landingspagina.
- **Verbruik per dag:** dagwissel volgens de klok van de digitale meter (`gas_timestamp`, geen NTP nodig). Beginstanden en verbruik gisteren in NVS (`en_day`, `en_i0`, `en_g0`, `en_yi`, `en_yg`; 1× per dag geschreven). Gisteren is leeg als de vorige gekende dag niet gisteren was. `/json`: `ed` (jjmmdd), `ei`/`ey` (kWh), `gi`/`gy` (m³), `gb` (gas brandt). Niet in de Sheet.
- **Verwarmingskaart met Proliphix:** de tekstregel wordt een symboolregel: 🌅 ochtend, ☀️ dag, 🌆 avond, 🌙 nacht, ✋ aangepast, 🔒 hold, + setpoint, dan ⏭ begintijd + symbool + setpoint van het volgende blok (uit het weekschema en de verhuurperiodes van de Proliphix, elk uur gelezen). ⚠️ = Proliphix onbereikbaar, ⛔ = Proliphix staat op Off. Knop "terug naar schema" = ↩. `/json`: `plx_pr`, `plx_np`, `plx_nt` (min na middernacht), `plx_ns` (°C). De rode cirkel rond de vlam volgde al "Proliphix verwarmt echt" (sinds v1.18).

### v1.24 (14dec26) — DHT22-uitval, trage Google-POST, herstarts Proliphix
- **Dauwpunt "verouderd":** geeft de DHT22 langer dan 15 min geen geldige meting, dan wordt het oude dauwpunt niet meer gebruikt. Dauwpuntbeveiliging gepauzeerd (effectief setpoint = gewoon setpoint, Dew Alert 0), `/json` `g` = `null`, `/advanced` "onbekend — beveiliging gepauzeerd". Aanleiding: Sjalay 14/12, DHT22 vast om ±03:10, setpoint bleef op 7,2 °C door een dauwpunt van uren oud. De dauwpuntbeveiliging mag nu dus aan blijven.
- **Google-POST wacht 10 s** (was 5 s). Een time-out bij het lezen van het antwoord telt als **"te laat"** (aparte teller in `/advanced`), niet meer als fout: de rij stond er dan meestal wel (Apps Script antwoordt soms pas na ±5 s). Kolom "POST fouten" (key `D`) = echte fouten.
- **Proliphix:** herstarts worden **geteld in NVS** (`plx_rb`, `plx_rbt`, `plx_rbs`; opstartmoment = klok − uptime van de Proliphix, telkens bij de detaillezing) en getoond in `/advanced` → Proliphix-details → "Herstarts". **Geen mail meer** (bit 16 vervalt). "Proliphix antwoordt niet" (bit 1) al na **10 min** (was 1 u). Beslist door Filip 14/12: de Proliphix mag af en toe herstarten.

### v1.23 (11dec26) — DS18B20-namen en -rollen blijven bij hun sensor
- **Probleem (Sjalay 11/12):** namen en rollen (kamer, boiler, kelder, CV-aanvoer, SWW-aanvoer) hingen aan het **volgnummer**, niet aan het adres. "Herscan DS18B20-bus" nummerde opnieuw in de volgorde van de bus (die hangt af van de adressen): na het bijplaatsen van sensoren, of als er tijdens de scan één even niet antwoordde, schoven de nummers op en stonden namen en rollen bij een andere sensor (verwarming op de verkeerde temperatuur).
- **Herscan op adres:** een bekende sensor houdt zijn nummer, naam en rollen; **nieuwe sensoren komen achteraan** met een standaardnaam (nooit de naam van een vroegere sensor); een bekende sensor die niet antwoordt, **blijft staan** met status "geen antwoord".
- `/settings`: per sensor het **adres** (16 hex-tekens, zoals in het configbestand), de temperatuur nu en de status; knop **vergeten** voor een sensor die niet antwoordt (niet voor de kamersensor; nummers erboven schuiven op mét naam en rollen). Tip op de pagina: sensor in de hand opwarmen om hem te herkennen.
- **Config terugzetten:** DS-namen en -rollen gaan via het **adres** naar de juiste sensor (ook op een vervangbord met dezelfde sensoren). Oude bestanden zonder adressen: zoals vroeger op nummer. Een kamerrol die niet herkend wordt, laat de huidige keuze staan.
- Lezing: antwoordt niemand (alle bytes 0xFF), dan telt dat als fout, niet als −0,06 °C.

### v1.22 (11dec26) — `/json` in de nieuwe Sheet-volgorde, DS-rollen hernoemd
- `/json` per groep in de volgorde van Apps Script v1.9, **essentie eerst**: basis (`room`) · verwarming living (`d`, `dsk`, `y`, `c`, `b`, `F`, `bu`, `h`, Proliphix) · andere temperaturen en klimaat (`E`, `e`, `f`, `g`) · SWW (`k`, `j`, `i`, `G`) · energie (`pb`, `pk`, `pl`, `pf`–`pi`, `ps`) · verlichting en aanwezigheid (`pw`, `kwh`, `l`, `m`, `t`, `n`, `s`, `r`, `o`–`q`) · P1-details (`pa`, `pj`, `pc`–`pe`, `pm`–`pr`, `pu`, `pt`, `wa`, `pv`) · diagnose (`a`, `J`, `K`, `u`, `v`, `w`, `z`, `A`, `D`, `B`, `C`). **Sleutels ongewijzigd.**
- **`x` (aantal DS18B20's) weg:** dat getal komt uit de laatste scan en verandert nooit tijdens het loggen. `/advanced` toont het nog bij het laden van de pagina.
- DS-rollen hernoemd in `/settings`, `/advanced` en de config-export: **ketelpomp → CV-aanvoer** (naar de radiatoren), **retour → SWW-aanvoer** (naar de boiler). NVS-sleutels `ds_pump` / `ds_return` en json-sleutels `F` / `G` blijven.

### v1.21 (6dec26) — verbruik lampen via de Shelly's
- Elke Shelly die aan een pixel gekoppeld is, wordt **één keer per minuut** uitgelezen (telkens één Shelly per keer, 1 s ertussen): Gen2/Gen3 `/rpc/Switch.GetStatus?id=0` → `apower` (W) en `aenergy.total` (Wh); Gen1 `/meter/0` → `power` en `total` (watt-minuten). Sjalay: 4 × Shelly Plug S Gen3.
- **Eigen teller per lamp** = som van de **toenames** van de Shelly-teller. Valt de Shelly-teller terug (stroomonderbreking, update), dan telt enkel de nieuwe stand: het totaal blijft kloppen. Bewaard in NVS (`lw_px`, `lw_rst`) om het kwartier en vóór elke geplande herstart; knop **op 0** (`/lamp_reset?t=`, admin).
- `/advanced`: blok **Verbruik lampen (Shelly)**: per lamp vermogen nu, verbruik (kWh) en status; totaal met datum van de laatste reset.
- `/json` (enkel als er Shelly's ingesteld zijn): **`pw`** (W nu, totaal) en **`kwh`** (verbruik lampen), dezelfde sleutels als ROOM v3.20. Apps Script v1.8.
- De Shelly op de voeding van de controller hangt niet aan een pixel en telt niet mee.

### v1.20 (6dec26) — Proliphix-uptime juist gelezen
- OID 2.1.1 (`systemUptime`) geeft op deze NT10e-firmware **`u:mm:ss`** (bv. `3:56:07`), **niet seconden** zoals de API zegt. De sketch las daar het eerste getal (3) uit = "3 s aan" → het herstartalarm stond voortdurend aan en Apps Script mailde "Proliphix is herstart" telkens het even uitging (na een mislukte detaillezing, ±om de 7–8 u). Nieuw: `plxUptime()` leest `u:mm:ss`, `u:mm`, een vorm met dagen ervoor, of gewone seconden.

### v1.19 (3dec26) — branduren-teller
- **Versienummers tellen vanaf nu gewoon door** (geen letterversies meer); kop van de sketch opgekuist.
- **Branduren-teller:** tijd dat relais 1 (verwarming, niet bij Proliphix) **of** relais 2 (SWW) aan staat, één keer geteld als beide aan zijn. Bewaard in NVS (`bu_sec`) om het kwartier en vóór elke geplande herstart (OTA, Opslaan, /reboot, terugzetten); bij een crash max. 15 min verlies.
- `/advanced`, blok Verwarming: rij **Branduren ketel** met knop **op 0** (`/burn_reset?t=`, admin); de browser stuurt de datum mee (`bu_rst`), want de controller heeft geen klok.
- `/json`: **`bu`** (minuten) in de groep verwarming: met Proliphix diens teller, anders de eigen teller. Sheet-kolom S "Branduren" (Apps Script v1.6).
- `CFG_LABELS`: `bu_sec`, `bu_rst` (worden niet teruggezet).

### v1.18h (3dec26) — `/json` in Sheet-volgorde
- `/json` opgebouwd per groep, in dezelfde volgorde als de Sheet (Apps Script v1.5): identiteit · temperaturen · vocht · verwarming (+ Proliphix) · SWW · licht/beweging · verlichting · elektriciteit · gas/water · diagnose. **Zelfde sleutels en waarden**, enkel de volgorde (leesbaarder).

### v1.18g (3dec26) — DS-kamersensor naar de Sheet (Ysermonde)
- Met Proliphix stuurt `/json` ook **`dsk`** = de eigen DS-kamersensor (null als hij ontbreekt). `d` (Temp1) is daar de Proliphix. Zonder Proliphix (Sjalay) wordt `dsk` **niet** meegestuurd: daar is die waarde al Temp1, dus niets dubbel.
- Voor Apps Script **v1.4a** (kolom BM "DS kamer (°C)"). In Ysermonde hangt de RoomSense boven de TV in de leefruimte (DS, DHT, LDR, PIR); de controllerbox in de badkamer boven de gasbrander.

### v1.18f (29nov26) — branduren en alarmcode naar de Sheet
- `/json` (enkel met Proliphix): **`plx_bu`** branduren (min, teller), **`plx_ck`** klok van de Proliphix nu (lokale tijd, s), **`plx_al`** alarmbits: 1 geen antwoord > 1 u · 2 laag-temperatuuralarm · 4 Off · 16 herstart < 1 u · 32 hold. Voor Apps Script **v1.4** (kolom Branduren + mails).

### v1.18e (29nov26) — verhuurperiodes en branduren op 0
- `/advanced`, blok **Verhuurperiodes (Proliphix)**: de 20 "special days"-vakjes van de Proliphix (startdatum, aantal dagen, dagtype). **Toevoegen** (datum, 1–240 dagen, In/Out/Away; controle op overlap en vrije vakjes) en **verwijderen** (`/plx_sd_add`, `/plx_sd_del`, admin). De Proliphix schakelt zelf naar dat dagtype en daarna terug, telkens bij het begin van een schemablok.
- Gelezen in 2 × 10 vakjes, in de minuutlezingen net na de uurlijkse detaillezing (nog steeds 1 verzoek tegelijk).
- **Branduren op 0** (`/plx_usage0`, admin, met bevestiging).

### v1.18d (29nov26) — Proliphix bedienen vanuit `/advanced`
- **Hold** (knop naast "terug naar schema"): huidig setpoint vasthouden, schema uit tot "terug naar schema" (`/plx_hold`, admin). Op de landingspagina verschijnt "terug naar schema" enkel bij een tijdelijke aanpassing (override), **niet bij hold**: huurders kunnen een hold dus niet ongedaan maken.
- **Alarmen wissen** (`/plx_alarm_clear`, admin): 4.2.11 / 4.2.13 / 4.2.9 = 3. Komt meteen terug als de oorzaak er nog is.
- **Klok gelijkzetten** (`/plx_clock?t=`, admin): de browser stuurt zijn lokale tijd; de controller telt de verstreken tijd bij en schrijft 2.5.1.
- Na hold/wissen/klok leest de controller meteen de details opnieuw. Eén opdracht per keer (klok, wissen, hold, schema, setpoint), elk max. 3 pogingen.

### v1.18c (29nov26) — Proliphix-details en OTA-beveiliging
- `/advanced`, blok **Proliphix-details** (alleen lezen): toestel (naam, model), **klok** met afwijking t.o.v. de browser, uptime, modus/toestand/ventilator, schema (status, periode, dagtype), sensoren, **alarmen**, **branduren** sinds de laatste reset, **weekschema** (dagtype per weekdag; per dagtype de 4 periodes met begintijd en temperatuur; huidige periode gemarkeerd).
- Gelezen **om het uur in hetzelfde verzoek** als de minuutlezing (dus nog steeds 1 verzoek per minuut), of meteen via **Vernieuwen** (`/plx_details`, admin). Mislukt de grote lezing, dan gewoon verder met de minuutlezing en een uur later opnieuw.
- **OTA-beveiliging:** `/update` weigert bestanden met VOLLEDIG/merged/bootloader/partitions in de naam, en elk bestand zonder app-beschrijving op byte 32 (magic `0xABCD5432`). Foutmelding legt uit welk bestand wel.

### v1.18b (29nov26) — orde in `/advanced`
- Blok **Verwarming** enkel bediening en regeling (Proliphix-status, laatste opdracht, Auto/Relais, setpoint, ketelvraag, duty-cyclus; hysterese en effectieve setpoint enkel bij relais).
- Nieuw blok **Metingen**: alle sensoren in één tabel met kolommen Temp / Vocht / Status: ▶ Regeling (bron die de verwarming gebruikt), Proliphix, DHT22, elke DS18B20, dauwpunt ("n.v.t." zonder DHT22), melding. Met Proliphix: "eigen sensoren enkel ter info" i.p.v. "verwarming geblokkeerd". Blok "Alle DS18B20-sensoren" vervalt.
- Diagnose naar het blok **Controller**: Proliphix-IP/tellers/HTTP-code, DHT22-fouten, power cycle met resetknop, aantal DS18B20.

### v1.18 (29nov26) — Proliphix-koppeling (Ysermonde)
- Verwarming via de **web-API van een Proliphix-thermostaat** i.p.v. relais 1. Plan en API: [PROLIPHIX](PROLIPHIX.md).
- `/settings`: **Verwarming via** Proliphix (standaard) / Relais 1, **Proliphix IP**, gebruiker, wachtwoord (geheim, `***` in de export). **Zonder Proliphix-IP regelt relais 1 zoals voorheen** (Sjalay ongewijzigd).
- Elke 60 s één leesverzoek (temp, setpoint, verwarmt, schemastatus, modus, periode) vanuit `loop()`. Bij 401 één keer opnieuw.
- Schuiver 🔥 = setpoint naar de Proliphix (**override** tot het volgende schemablok), minstens 5 °C. Nieuw adres **`/plx_schedule`** (knop "terug naar schema", landingspagina en `/advanced`). De controller zet de Proliphix nooit op Off.
- Relais 1 blijft in rust; `heating_on` (`b`) = Proliphix verwarmt, `d` = Proliphix-temperatuur (null als ouder dan 3 min), `y` = Proliphix-setpoint. Sheet ongewijzigd. Nieuwe `/json`-sleutels `plx_ok`, `plx_t`, `plx_sp`, `plx_st`, `plx_md`, `plx_tx`.
- `/advanced`: rij Proliphix (status, OK/fouten, laatste HTTP-code, laatste opdracht); Auto/Handmatig-relais verborgen. Broodkruimel `PLX`.

### v1.17 (28nov26) — config terugzetten
- `/settings` → "Configuratie bewaren" → **Terugzetten**: configbestand kiezen; de browser leest het, toont een voorbeeld (met waarschuwing als het van een andere room komt) en stuurt na bevestiging de instellingen als `sleutel<TAB>waarde`-regels naar **`POST /config_restore`** (admin). Geen JSON-bibliotheek op de controller.
- De controller schrijft elke sleutel met het juiste type uit de labeltabel (nieuwe kolom `rt` in `CFG_LABELS`: bool, int, uchar, float, tekst) en herstart na 3 s. Werkt ook met bestanden van v1.16.
- **Niet teruggezet:** wachtwoorden (`***`), Wi-Fi-naam, DS18B20-adressen en -aantal (vult de controller zelf in bij het scannen), oude LDR-sleutel, sleutels zonder label. Het antwoord toont wat overgeslagen werd.

### v1.16 (28nov26) — config-export
- Nieuw adres **`/config.json`** (admin, achter login): alle sleutels van de NVS-naamruimte `sjalay-cfg`, automatisch overlopen (`nvs_entry_find`), elk met **label** en waarde: `"hmin": { "label": "Minimum kamer-setpoint (graden C)", "value": 5 }`. Kop met room, versie, datum (van de browser), MAC en IP.
- Volgorde = volgorde van `/settings`, daarna de bedieningsstanden; sleutels zonder label achteraan met "(geen label)". Labeltabel `CFG_LABELS` bovenaan de sketch (reeksen zoals `pixel_nick_*`).
- Wachtwoorden (Wi-Fi, login) als `***`. Floats (dauwpuntmarge, hysterese) als getal, andere blobs (DS18B20-adressen) als hex.
- `/settings`: blok "Configuratie bewaren" met **Bekijken** en **Downloaden** (`<room>_config_<datum>.json`). Enkel exporteren, niets terugzetten.
- Configbestanden worden in `bin/` bewaard, naast de firmware.

### v1.15 (27nov26) — login en beveiliging
- Instelbare login in `/settings`: gebruikersnaam, wachtwoord (leeg laten = niet wijzigen), "Landingspagina van buitenaf" (login vragen / open). NVS `au_user`, `au_pass`, `au_ext`. Gebruikersnaam of wachtwoord leeg = geen login (gedrag zoals v1.14d).
- Digest-login (realm "Vakantiehuis"). Eigen netwerk (zelfde subnet): landingspagina en haar bediening open, al de rest login. Van buitenaf: alles login (behalve met de optie "open"). `/ver` en het setup-AP blijven open.
- OTA-upload: zonder geldige login wordt er niets geschreven.
- 5 foute pogingen per IP → 5 min blokkering (HTTP 429). `/advanced` → Controller: regel "Login" met de stand, de soort verbinding en de tellers.
- `/json`, Sheet en de bediening zelf ongewijzigd.

### v1.14d (26nov26) — DNS bij een vast IP
- **Aanleiding:** na v1.14c crashte het Ysermonde-bord niet meer, maar elke POST faalde met HTTP -1 na 12 s zolang er een vast IP ingesteld was (.212, dat ook aan een Apple Watch werd uitgedeeld, én .90, zonder conflict). Met DHCP: 8 geslaagde POSTs op rij (18:32–19:07). Besluit: de naamopzoeking (DNS) werkt niet met de DNS-instelling van het vaste IP.
- Vast IP: `WiFi.config(ip, router, 255.255.255.0, router, 8.8.8.8)`; nieuwe functie `checkStaticDns()` na het verbinden en elke minuut: is DNS 1 leeg (0.0.0.0), dan `WiFi.setDNS(router, 8.8.8.8)`.
- `/advanced`, Controller: regel **DNS** met `WiFi.dnsIP(0)` · `WiFi.dnsIP(1)` (vast IP of DHCP).
- Huisregel (Filip): vaste IP's onder .100, buiten de DHCP-reeks van de router.

### v1.14c (26nov26) — SNTP-crash, opstart zonder warmtevraag
- **Aanleiding:** het Ysermonde-bord (thuis, op het eigen netwerk) herstartte elke ±5 min met `PANIC@POST`; daardoor kwam er nooit een rij in de Sheet. Backtrace (vertaald met de .elf van de v1.14b-build): `sntp_request` → `dns_gethostbyname` → `dns_alloc_pcb` → `udp_new_ip_type` → assert "Required to lock TCPIP core functionality!". "@POST" was toeval: de loop was aan het posten toen de lwIP-taak crashte. Ook met Claude's build (Async TCP 4.0.0), dus niet de bibliotheekversie. De Sjalay (4G) had er geen last van.
- **Oplossing:** `setenv("TZ")`, `tzset()` en `configTzTime(...)` verwijderd. De sketch gebruikte de klok nergens (geen `localtime`/`strftime`): de tijdstempel in de Sheet komt van Google, de klok op de pagina's van de browser.
- `room_temp_reliable` en `boiler_temp_reliable` starten op `false`: pas betrouwbaar na de eerste geldige meting. Voorheen stond de kamertemperatuur bij de opstart op 0 °C en "betrouwbaar", zodat relais 1 in automatische modus enkele seconden AAN ging (`[RELAIS1] -> AAN` meteen na de opstart, ook in de Sjalay → korte warmtevraag aan de WOLF bij elke herstart).
- Relaispinnen: eerst `gpio_set_level(..., rust)`, daarna `pinMode(OUTPUT)`.
- `/advanced`: AAN/UIT-tekst naast "Automatische modus" en "Relais (handmatig)" (verwarming en SWW) wordt na het schakelen meteen bijgewerkt.
- Titels van `/advanced`, `/settings` en `/update`: room-naam (was vast "Sjalay").
- `/json`, Settings en Sheet ongewijzigd.

### v1.14b (26nov26) — stabiel setup-AP
- Aanleiding: bij de eerste setup van de Ysermonde-controller (26/11) viel de verbinding met het AP weg tijdens het invullen van `/settings`.
- Het AP heet nu **"Vakantiehuis-Setup"** (was "Sjalay-Setup"), naam in `#define AP_SSID`.
- AP-modus = `WIFI_AP` (was `WIFI_AP_STA`): `WiFi.disconnect(true)` vóór het AP start, zodat de client niet meer op de achtergrond het opgeslagen netwerk zoekt en de radio niet meer van kanaal springt.
- Omdat de client nu niet meer zelf terugverbindt: zit er 5 min (`AP_RETRY_MS`) geen toestel op het AP, dan herstart de controller en probeert hij de Wi-Fi opnieuw (nodig als de router na een stroompanne later klaar is dan de controller). Met een toestel op het AP nooit.
- `/json`, Settings en Sheet ongewijzigd.

### v1.14a (26nov26) — opkuis + compileerfix
- De sketch compileerde niet in de Arduino IDE: de automatische prototypes komen vóór de eerste functie, maar `struct NvsNs` (sinds v1.10) stond pas verderop → "'NvsNs' was not declared in this scope". De struct staat nu bovenaan bij de andere vroege declaraties. Werking ongewijzigd.
- Versiegeschiedenis uit de kop van de sketch verhuisd naar dit bestand.

### v1.0 – v1.14

| Versie | Inhoud |
|---|---|
| v1.14 (26/11) | HomeWizard P1-meter: IP in `/settings` (leeg = geen P1), elke 10 s `GET /api/v1/data`, eigen kleine JSON-lezer (ook gas via `external`). `/json` + `pa`–`pv`, `wa` = 2. `/advanced`: blok "Energie (P1-meter)"; landingspagina: energiekaart. Enkel zichtbaar met een P1-IP |
| v1.13 (25/11) | Map en `.ino` hernoemd naar `ESP32-C6_VAKANTIEHUIZEN_CONTROLLER`. Versie in de kop van elke pagina. `/update` met voortgangsbalk en "terug online" (via nieuw `GET /ver`) |
| v1.12 (25/11) | "Verwarming aanwezig" en "SWW-boiler aanwezig" in `/settings` (uit = relais altijd uit, bediening verborgen). `/json` + `J`/`K`. Eerste stap voor Ysermonde |
| v1.11 (20/11) | Vorstfix: meetondergrens kamer en boiler naar −10 °C (onder 5 °C gold de kamersensor als defect → verwarming geblokkeerd, 15/11). Patroon gezien door Filip |
| v1.10 (11/11) | Eigen DHT22-uitlezing `dhtRead22()` i.p.v. de Adafruit-bibliotheek (oorzaak `INT_WDT`-herstarts). Teller "fouten op rij" 32-bit. NVS-bezetting op `/advanced`. OTA robuuster (vastgelopen update afbreken, reden tonen, herstart vanuit `loop()`) |
| v1.9 (10/11) | USB CDC On Boot uit en `releaseUsbPins()`: IO12/IO13 vrij voor I2C (SCD41) |
| v1.8 (2/11) | Minimum kamer- en boiler-setpoint instelbaar (2–25 / 3–50 °C) |
| v1.7 (28/10) | LDR-schaal omgekeerd: 0 = donker, 100 = fel (oude Sheet-rijen omgerekend) |
| v1.6 (28/10) | Relais 3 schakelt de hele sensorrail; DS18B20/LDR niet lezen tijdens de cycle, 85,0 °C erna negeren |
| v1.5 (28/10) | POST-doorverwijzing niet meer volgen (200/302/303 = OK); reset-reden met fase; dauwpuntbeveiliging aan/uit; DHT22 power cycle via relais 3 (IO19) |
| v1.4 (25/10) | Diagnose (reset-reden, opstartteller), DHT22-bewaking, POST-timeout 5 s en foutenteller, 3 extra DS18B20-rollen, `null` bij DHT-uitval, negatieve dauwpuntmarge |
| v1.3 | Veld `y` (effectief setpoint) in `/json` |
| v1.2 | `/json` met compacte letter-sleutels; nieuw Apps Script |
| v1.1 (1/10) | Verwarmingsminimum 5 °C, statuscirkels op de landingspagina |
| v1.0 (1/10) | Opgeruimde release, Sheets-interval instelbaar, boilerbereik 10–60 °C |
| v0.1–v0.16 | Platform, sensoren, verwarmings- en SWW-logica, powerpixels, Shelly, landingspagina, mDNS, bed-modus |

## Apps Script

| Versie | Inhoud |
|---|---|
| v1.10 (14/12) | Mail **"DHT22 uitgevallen"** als key `B` (mislukte lezingen op rij, ±5 s per lezing) ≥ 180 (±15 min), herhaling elke 6 u, en **"DHT22 meet weer"** bij `B` = 0. Geen mail meer bij een herstart van de Proliphix; tekst "antwoordt niet" → 10 min (sketch v1.24) |
| v1.9 (11/12) | **Nieuwe kolomvolgorde, essentie eerst** (66 kolommen A–BN): A–B basis (Huis nu in **B**, huisfilter in **B1**) · C–I verwarming living (Kamer, Kamer DS, Set, HEAT, CV-aanvoer, Branduren, Dew Alert) · J–N andere temperaturen en klimaat · O–R SWW (Boiler, SWW Set, SWW pomp, SWW-aanvoer) · S–AB energie · AC–AM verlichting en aanwezigheid · AN–BB P1-details · BC–BN diagnose (Uptime, Verwarming/SWW-boiler aanwezig, Vocht-bron, …). Hernoemd: Ketelpomp → **CV-aanvoer (°C)**, Retour → **SWW-aanvoer (°C)**, DS kamer → **Kamer DS (°C)**. **DS count** weg (schuift achteraan buiten de tabel, data blijft; mag met de hand gewist worden). Rij 1 (filter, titel) wordt na het herschikken opnieuw opgebouwd |
| v1.8 (6/12) | Kolommen **Vermogen lampen (W)** (`pw`) en **Verbruik lampen (kWh)** (`kwh`) in de groep verlichting (67 kolommen; elektriciteit nu AH–AZ, gas/water BA–BE, diagnose BF–BO). Installeren / herstellen voegt ze op hun plaats in |
| v1.7 (3/12) | Kolom S **Branduren (u)**: uren met 2 decimalen (de controllers sturen minuten in `bu`). Bestaande rijen eenmalig omgerekend door Installeren / herstellen (of vanzelf bij de eerste POST) |
| v1.6 (3/12) | **Opkuis:** menu **Vakantiehuizen** in de Sheet met 4 functies (Installeren / herstellen · Testmails sturen · Alarmen wissen · Huislijst herbouwen); al de rest intern (`_`). Oude functies weg (archief v1.3, losse tests, setupHeaders, stopNoDataFor). Trigger heet nu `uurlijkseControle` (Installeren vervangt de oude). Kolom S Branduren = key `bu` (oudere rijen `plx_bu`) |
| v1.5 (3/12) | **Nieuwe kolomvolgorde per soort** (A–C identiteit · D–J temperaturen · K–O vocht · P–S verwarming · T–V SWW · W–Y licht/beweging · Z–AE verlichting · AF–AX elektriciteit · AY–BC gas/water · BD–BM diagnose). Namen: Temp1 → Kamer (°C), Temp2 → DHT22 (°C), Kamer → Huis. `herschikKolommen()` verplaatst de bestaande kolommen (data blijft); doPost doet het vanzelf bij de eerste POST |
| v1.4a (3/12) | Kolom 65 (BM) **DS kamer (°C)** = `dsk` (enkel Ysermonde/Proliphix). Ontbrekende koppen achteraan worden bij de eerste POST vanzelf ingevuld |
| v1.4 (29/11) | Kolom 64 (BL) **Branduren (min)** = `plx_bu` (kop vanzelf bij de eerste POST). **Proliphix-mails** per huis met herstelmelding: geen antwoord > 1 u, laag-temperatuuralarm, Off, herstart, klok > 10 min fout, hold > 3 dagen (dan elke dag). `testPlxAlarm()` |
| v1.3b (27/11) | Huisfilter begint op rij 1 (zwarte balk) i.p.v. de koprij: de filterknopjes staan niet meer in de kolomkoppen (die wrapten). Criterium = formule "koprij of gekozen huis" |
| v1.3a (25/11) | Archief-functie: eerst vastgezette rijen/kolommen losmaken, archief overslaan als "Data" leeg is |
| v1.3 (24/11) | Eindschema 63 kolommen A–BK per soort data, één Sheet voor alle huizen met huisfilter in C1, alarm per huis, `testYsermonde()`; overstap met `archiveerEnNieuweKoppen()` (oude rijen naar "Archief v1.2") |
| v1.2 (2/11) | Vorstalarm per mail (kamer/boiler/kelder) + "geen data"-melding; logt altijd naar tabblad "Data" |
| v1.1 (25/10) | Kolommen voor sketch v1.4, notaties (1 decimaal, tijdstempel) |
