# Sjalay (Recht)

Vakantiewoning met WOLF-gasketel en boiler. De controller staat in de kelder naast ketel en boiler; de RoomSense-box (temperatuur, vocht, licht, beweging) hangt in de living.

- **Deel A, voor familie en huurders:** hoe je de verwarming, het warm water en de lampen gebruikt. A1 is bedoeld om door te sturen via WhatsApp.
- **Deel B, voor Filip:** installatie en openstaande punten ter plaatse.

Gemeenschappelijke techniek (sketch, `/json`, Sheet): [TECHNIEK.md](TECHNIEK.md).

---

# Deel A — Gebruik

## A1. Kort bericht voor WhatsApp

```
🏠 Verwarming in de Sjalay

1️⃣ De oude WOLF-thermostaat aan de muur naast de keuken moet ALTIJD AAN blijven staan. Niet uitzetten, niet verdraaien.

2️⃣ Bediening gaat via de app: verbind met het wifi van de Sjalay en open
http://sjalay.local/
(lukt dat niet: http://192.168.50.10/)

3️⃣ 🔥 Verwarming: schuif de balk op de gewenste temperatuur. 20–22 °C is ideaal. Het grote getal is de temperatuur in huis, het getal tussen haakjes is de temperatuur waarop geregeld wordt.

4️⃣ 🚿 Warm water: schuif de balk op de gewenste temperatuur van de boiler. Dit staat los van de verwarming.

5️⃣ 👋 Bij vertrek: zet het warm water minstens een halve dag vooraf op 10 °C. Raak verder niets aan, ook de thermostaat niet.

Werkt iets niet? Kijk of het wifi van de Sjalay aanstaat en of de pagina laadt. Anders: laat het Filip weten.
```

## A2. De thermostaat aan de muur (niet aanraken)

De oude WOLF-thermostaat naast de keuken is het "brein" van de ketel. De verwarming draait alleen als hij aanstaat. Filip heeft hem ingesteld:

- **Linkse draaiknop:** het pijltje links op het display staat naast het **zonnetje**. Op het display staan ook het kraantje (warm water) en het "aan"-symbool.
- **Rechtse draaiknop:** het pijltje rechts staat naast de schaal **+4 … 0 … −4**. Dit is de **maximale kamertemperatuur**: naast **0** is het max. **20 °C**, elke stap naar boven +1 °C (tot +4 = **24 °C**), elke stap naar onder −1 °C (tot −4 = **16 °C**). Aanbevolen: **20–22 °C** (tussen 0 en +2).

## A3. De app (landingspagina)

Open **http://sjalay.local/** met een telefoon, tablet of laptop op het wifi van de Sjalay. De pagina ververst vanzelf.

| Wat je ziet | Wat het doet |
|---|---|
| **Gele balk** bovenaan | Naam van de plek ("Sjalay") |
| **Vierkante tegels met 💡 en een naam** | Eén tegel per lamp of lampgroep. **Tik** om aan of uit te zetten. Aan = tegel in de gekozen kleur, uit = wit. Sommige tegels schakelen ook een stopcontact mee |
| **🌙 gedimde tegel** | De eerste lamp is vergrendeld omdat de bed-modus aanstaat |
| **🛏️ ronde knop** | **Bed-modus** (nachtmodus): de eerste lamp blijft uit. Donkerblauw = aan |
| **🔄 / ✋ ronde knop** | Eerste lamp **automatisch** (🔄: aan bij beweging als het donker is) of **handmatig** (✋, groen). Tik om te wisselen |
| **Kleurcirkel** | Kies de kleur van de lampen |
| **🔥 kaart (verwarming)** | Groot: de **gemeten temperatuur** in huis. Tussen haakjes **(→ 21°)**: de temperatuur waarop geregeld wordt; die kan iets hoger zijn dan jouw keuze om vochtproblemen te voorkomen (normaal). Daaronder de **schuifbalk** om de gewenste temperatuur te kiezen |
| **🚿 kaart (warm water)** | Groot: de **temperatuur van de boiler**. Tussen haakjes het doel. De **schuifbalk** (10–60 °C) kiest de boilertemperatuur, los van de verwarming |
| **Rode cirkel rond 🔥 of 🚿** | De verwarming of de boilerverwarming is **nu actief**. Wit = rust |
| **⚙️ onderaan** | Technische pagina voor Filip, niet nodig voor gebruikers |

**Goed om te weten**
- De verwarming reageert niet onmiddellijk; het huis warmt geleidelijk op.
- Je hoeft nooit "handmatig" te schakelen: de controller regelt automatisch.
- Zonder stroom op de controller (de kast in de kelder) draait de verwarming **niet**. De ketel blijft dan veilig uit; de vorstbeveiliging van de ketel blijft werken.

## A4. Als iets niet werkt

1. Staat het **wifi** van de Sjalay aan en ben je ermee verbonden?
2. Staat de **WOLF-thermostaat** nog aan (display brandt)?
3. Laadt de pagina niet: probeer **http://192.168.50.10/**, wacht even en probeer opnieuw.
4. Blijft het mislukken: laat het Filip weten. Noodoplossing: A5.

## A5. Terugdraaien naar de oude toestand (zonder controller)

Handgeschreven instructie van Filip (25/10/2026), ook in de ketelkast bij de gele en blauwe klemmen. Enkel gebruiken als de controller definitief niet meer werkt.

**1. In de ketelkast**
1. Zet de **230 V-voeding van de verwarming UIT**: grijs bakje op de muur, **rode knop indrukken**.
2. In de kast, boven de gekleurde blokjes, zit een **witte tape** met **2 draadjes en een ijzeren brugje**.
3. Schroef met een kleine **platte (−) schroevendraaier** de draadjes in het **gele** en het **blauwe** blokje los en vervang ze:
   - **gele blokje:** het **brugje** (of een kortsluitdraadje);
   - **blauwe blokje:** het **rode en het witte draadje** (de oorspronkelijke voeler). Polariteit maakt niet uit.
4. Schroef alle **4 schroefjes** weer vast en sluit het deksel met **2 kruisschroeven (+)**.
5. **Stroom verwarming weer aan:** groene knop (grijs bakje).

**2. In de living, aan de WOLF-thermostaat**
1. Druk de **rechtse ronde knop** in: "WEERGAVE".
2. Draai **3 kliks naar rechts**: "VAKMAN". Indrukken: "CODE NR."
3. Draai naar "0", dan **1 klik rechts**: "1". Indrukken: "INSTALLATIE".
4. Draai **1 klik rechts**: "KETEL". Indrukken: "HG00".
5. Draai naar rechts tot "**HG24**" ("3"). Indrukken: "3" knippert.
6. Draai naar links tot "**1**". Indrukken: "1" wordt gekozen.

→ **Nu werkt alles weer zoals oorspronkelijk.**

*Voor Filip:* de controllerdraden in het gele en blauwe blokje zijn twee UTP-paren: **oranje / wit-oranje** op E1 (verwarmingsrelais) en **blauw / wit-blauw** op SF (boilerrelais). Losgekoppelde draden afplakken met isolatietape.

---

# Deel B — Installatie (Filip)

## B1. Ketel en relais

**Toestellen:** WOLF F/CNK/U-25 (SN 168120/1144, 2014, 20–25 kW), boiler CB-155/FB-155/TB-155 (155 l), wandmodule BM 2744329 (eBUS, living). Vakmanniveau: rechtse knop indrukken → VAKMAN → code 1 → Ketel.

- **Verwarming via E1 (relais 1, IO10).** E1 = potentiaalvrije ingang op klemmenstrook X20 (gele klem), parameter **HG13 = 1**: open = verwarming geblokkeerd (pomp- en vorstbeveiliging blijven), gesloten = verwarming volgens de BM. Het relais mag enkel kortsluiten of openen, nooit spanning injecteren (op E1 staat 5 V van de ketel zelf). HG13 = 2 is bewust niet gebruikt: dan zou ook de vorstbeveiliging geblokkeerd zijn bij een open contact.
- **Warm water via SF (relais 2, IO2).** **HG24 = 3**: SF is een extern potentiaalvrij contact (gesloten = SWW-vraag). Klemmen op X20: `AF (grijs) — SF (blauw) — E1 (geel) — eBUS (groen)`. De WOLF-NTC is van SF losgekoppeld (mag in het voelerbuisje blijven); de BM toont dus geen boilertemperatuur meer, de DS18B20 van de controller meet die wel. Na een HG24-wijziging ketel uit en weer aan.
- **In gebruik:** de BM staat permanent op een comfortschema en blijft aan (A2). De controller regelt via E1 en SF.
- **Veiligheid:** nooit STB, maximumthermostaat of drukbeveiliging overbruggen. Relais zijn fail-safe: onbekrachtigd = open = geblokkeerd; ze staan uit vóór de Wi-Fi start, bij stroomuitval en bij een crash. Foto's van de klemmen nemen vóór je iets loskoppelt.
- **Relais 3 (IO19):** NC-contact in de 3,3 V-sensorrail voor een power cycle van DHT22, T-Bus en RoomSense (zie TECHNIEK §6). **Nog niet bedraad** (PCB-snede nodig, zie B4).

## B2. Netwerk, Raspberry Pi en Tailscale

| Onderdeel | Instelling |
|---|---|
| 4G-router | TP-Link Archer MR600 (Telenet ONE data-SIM), `192.168.50.1` |
| Subnet | `192.168.50.0/24`: DHCP-pool `.100–.199`, vaste IP's `.2–.99` (op 28/09 hernummerd van `192.168.1.0/24`, omdat Zarlardinge hetzelfde subnet gebruikte) |
| Vaste IP's | Pi `.2` · controller `.10` · Shelly-stopcontacten `.11–.14` |
| mDNS | `sjalay.local` |

- **Raspberry Pi 3B+** is **Tailscale subnet router** voor `192.168.50.0/24`: het hele Sjalay-netwerk is van overal bereikbaar zonder port forwarding. Setup: Raspberry Pi OS 64-bit, `sudo tailscale up --advertise-routes=192.168.50.0/24 --accept-dns=false`, IP-forwarding aan, route goedgekeurd in de adminconsole (`rpi-fidel-sjalay`). SSH: `ssh pi@192.168.50.2` of via Tailscale `ssh pi@100.77.122.107` (headless, geen VNC). Geen USB-lezer op de Pi gebruiken.
- **Controle 12/12/2026** (Debian 13 trixie, Tailscale 1.104.5, uptime 48 dagen, SD 48 % vol): Wi-Fi op **5 GHz**, signaal −24 dBm, vast IP `192.168.50.2` op `wlan0`; `eth0` niet gebruikt. Voeding (witte USB-lader 2,1 A) **in orde**: `get_throttled` = `0x80000` = geen onderspanning, wel ooit de **temperatuurgrens (60 °C)** geraakt: de Pi stond bovenop de router (warme lucht). Op 12/12 **naast de router** gezet (was 53,7 °C). **Key expiry** staat uit voor alle Tailscale-toestellen; **automatisch bijwerken** aan (`sudo tailscale set --auto-update`, 12/12). Meer over Tailscale (adressen, Mac-app, Funnel): repo Zarlardinge-Home-Automation, `docs/Zarlar_Portal_Plan.md` §1.4.
- **Netwerkkabel Pi ↔ router (LAN-poort):** robuuster dan Wi-Fi. Niets in te stellen: `eth0` krijgt een DHCP-adres en wordt de standaardroute, `wlan0` (`.2`) blijft als reserve, Tailscale merkt niets. Controle: `ip -br addr`, `ip route`.
- **Als Tailscale niet verbindt:** na een netwerkwissel Tailscale afsluiten en opnieuw openen. Helpt dat niet op de iPhone: de VPN-configuratie verwijderen en opnieuw toevoegen (incident 23–24/10). Op mobiele data loopt het soms via een relay (DERP) en is het trager.
- **Backup van de Pi** (24/10): `~/Desktop/sjalay-pi-backup.img.gz` op de Mac (10,2 GB, uitgepakt exact 15 552 479 232 bytes). Bewaren tot een reservekaart bewezen opstart (de eerste reservekaart startte niet; opnieuw met een ander merk en Imager-verificatie). Maken (op de Mac, via het lokale netwerk): `ssh pi@192.168.50.2 "echo '<wachtwoord>' | sudo -S dd if=/dev/mmcblk0 bs=4M status=none" | gzip -1 > ~/Desktop/sjalay-pi-backup.img.gz` (wachtwoord van de Pi: niet in deze publieke repo). Terugzetten met Raspberry Pi Imager ("Eigen image gebruiken").

### Pi heropbouwen (nieuw kaartje, ±30 min)

Opgemeten op 12/12/2026. Er hoeven **geen geheimen** bewaard te worden: het Wi-Fi-wachtwoord staat bij de inloggegevens, Tailscale maakt bij een nieuwe login zelf een nieuwe sleutel. Dit is de snelle weg; het volledige image (hierboven) blijft een extra.

**Huidige instellingen:** Raspberry Pi OS (Debian 13 trixie, 64-bit, zonder bureaublad) · hostnaam `fidel` · gebruiker `pi` · Wi-Fi van de Sjalay met vast IP `192.168.50.2/24`, gateway en DNS `192.168.50.1` (netplan via NetworkManager, `/etc/netplan/90-NM-*.yaml`) · `eth0`-profiel met DHCP staat al klaar (kabel insteken volstaat) · `/etc/sysctl.d/99-tailscale.conf` met `net.ipv4.ip_forward = 1` en `net.ipv6.conf.all.forwarding = 1` · Tailscale uit de officiële bron (`pkgs.tailscale.com/stable/debian trixie`), `--advertise-routes=192.168.50.0/24 --accept-dns=false` (RouteAll uit), automatisch bijwerken aan.

1. **Raspberry Pi Imager** op de Mac: *Raspberry Pi OS Lite (64-bit)*, kaartje van een gekend merk, **verificatie aan**. Bij *Instellingen bewerken*: hostnaam `fidel`, gebruiker `pi` + wachtwoord (inloggegevens), Wi-Fi van de Sjalay + land **BE**, **SSH aan** (wachtwoord).
2. Kaartje in de Pi, opstarten, 2 min wachten. Op de Mac de oude sleutel wissen en inloggen (de Pi krijgt eerst een DHCP-adres, `.100–.199`; zie de lijst in de MR600 of gebruik de naam):
   ```
   ssh-keygen -R 192.168.50.2 ; ssh-keygen -R fidel.local
   ssh pi@fidel.local
   ```
3. **Vast IP** (op de Pi; de verbinding valt even weg, daarna `ssh pi@192.168.50.2`):
   ```
   CON=$(nmcli -t -f NAME,TYPE con show | grep wireless | cut -d: -f1); echo "$CON"
   sudo nmcli con mod "$CON" ipv4.method manual ipv4.addresses 192.168.50.2/24 ipv4.gateway 192.168.50.1 ipv4.dns 192.168.50.1
   sudo nmcli con up "$CON"
   ```
4. **Bijwerken, forwarding en Tailscale:**
   ```
   sudo apt update && sudo apt full-upgrade -y
   printf 'net.ipv4.ip_forward = 1\nnet.ipv6.conf.all.forwarding = 1\n' | sudo tee /etc/sysctl.d/99-tailscale.conf
   sudo sysctl -p /etc/sysctl.d/99-tailscale.conf
   curl -fsSL https://tailscale.com/install.sh | sh
   sudo tailscale up --advertise-routes=192.168.50.0/24 --accept-dns=false
   sudo tailscale set --auto-update
   ```
   `tailscale up` toont een link: openen en inloggen met het Tailscale-account.
5. **Tailscale-console** (login.tailscale.com → Machines): de nieuwe machine hernoemen naar `rpi-fidel-sjalay`, bij *Edit route settings* de subnet route `192.168.50.0/24` **goedkeuren**, **Disable key expiry**, en de **oude** machine verwijderen (*Remove*).
6. **Test** vanaf de gsm op 4G met Tailscale aan: `http://192.168.50.10/` (controller) en een Shelly (`http://192.168.50.11/`). Controle op de Pi: `vcgencmd get_throttled` (`0x0`), `ip -br addr`.

## B3. Voeding van de controller

- **Nu:** VOLTCRAFT USPS-600 op **5 V** (max. 0,6 A), 2-polige SM-connector (rood +, zwart −), lange dunne kabel. Dat is krap voor ESP32 (Wi-Fi-pieken) + relais + sensoren.
- **Meebrengen:** vaste, geregelde **5 V, minstens 2 A**, korte dikke kabel (≤ 0,5 m), passende SM-stekker; polariteit meten vóór aansluiten. De ELIX-voeding (3–12 V, 800 mA) niet gebruiken zonder meting (niet gestabiliseerd, 4,5 V te laag, 6 V te hoog).
- **Shield v2.0:** twee 500 mA-PTC's (3V3- en 5V-baan). De relaisvoeding op de OPTION-connector loopt achter de 5V-PTC.
- **Shelly Plug** op de voeding van de controller (beslist 11/11): via de Shelly-app de controller van op afstand echt stroomloos maken en weer aanzetten, ook als hij niet meer reageert. Nodig om een vastgelopen DHT22 te resetten (een softwareherstart helpt daar niet).

## B4. Openstaande punten (ter plaatse)

**DHT22 dood sinds 26/10/2026 02:07.** Hij komt niet terug na een softwareherstart, enkel na een echte power cycle. Zonder vochtmeting is de dauwpuntbeveiliging niet actief (de regeling gebruikt dan het setpoint); de kamertemperatuur komt van de DS18B20. De sensor zelf is niet verdacht (dezelfde DHT22 werkt elders maanden zonder fout): de oorzaak zit in de opstelling. Vermoeden: de 3,3 V zakt weg door een zwakke voeding of het voedingspad (lange kabel, SM-connector, 5V-PTC). Relaisactiviteit is uitgesloten (geen relais actief bij de uitval).

Volgend bezoek, één ding tegelijk, daarna telkens enkele dagen kijken:
**11–12/12/2026:** na een herstart van de controller (21:37) liep de DHT22 om **23:37** weer vast, 's nachts zonder dat iemand iets aanraakte, en kwam niet meer terug (automatische power cycle kan niet: relais 3 niet bedraad). Kamerregeling had er geen last van (DS18B20 Living). Op 12/12 om **09:42** de RJ45 uit- en ingestoken. Patroon: 25–45 min, dan >12 u, dan 2 u → wijst eerder op een DHT22 die blokkeert of op de voeding dan enkel op het contact. Volgende stappen: loopt hij weer vast → nieuwe voeding (5 V/2 A); daarna nog altijd → sensor vervangen (reserve meebrengen).

**Bezoek 10–11/12/2026 (Sheet):** na een power cycle werkte de DHT22 weer, maar liep 's avonds telkens na **25–45 min** vast (19:53, 20:43); elke keer kwam hij terug door de **RJ45 aan de RoomSense even uit te trekken** (= sensor stroomloos). Na de laatste keer (±20:55) liep hij **meer dan 12 u zonder fout**, met dezelfde (oude) voeding. Geen schakelende verbruikers op die momenten (CV, SWW, lampen); de houtkachel staat 5 m van de RoomSense. **Hoofdverdachte: slecht contact in de RJ45-verbinding.** Volgende stap: afwachten; loopt hij weer vast: uur noteren, 3,3 V aan de DHT-pin meten, RJ45 aan beide kanten aandrukken of vervangen. Pas daarna de nieuwe voeding (5 V / 2 A, enkel de 5 V-uitgang) als verbetering.

- [ ] **Netwerkkabel meebrengen** (kort, ±0,5 m) voor de Raspberry Pi ↔ LAN-poort van de MR600 (zie B2).
- [x] **Sensor vervangen (31/12/2026, Filip ter plaatse):** oude sensor uit de RoomSense-print gesoldeerd, nieuwe uit de voorraad erin. Meet weer sinds **13:29** (eerste waarden 20,8 °C / 45 %, daarna 19,2 °C / 47,5 %). Opgemerkt: zowel de oude als de hele voorraad zijn **AM2302**, niet "DHT22". Dat is hetzelfde sensorelement van Aosong (zelfde protocol, zelfde code); AM2302 is de behuisde versie, vaak met ingebouwde pull-up. Volgende stap: 48 u opvolgen in de Sheet (kolommen DHT reeks / DHT fouten). Blijft hij werken, dan lag het aan de oude sensor. **Resultaat:** de nieuwe AM2302 liep op **1/1/2027 ±03:00** ook vast, na ±13,5 u (reeks loopt op, geen herstart van de controller). Dus **niet de sensor**: de oorzaak zit in de opstelling (3,3 V-voeding over de kabel, RJ45, 5V-PTC). Opvallend: drie keer 's nachts (11/12 23:37, 14/12 ±03:10, 1/1 ±03:00), zonder schakelende verbruikers. Volgende stap: 3,3 V meten aan de sensorpinnen op de RoomSense (ook na het vastlopen), en relais 3 (PCB-snede) of de Shelly Plug als automatische power cycle. **Kabel (Filip 1/1):** controller ±1,2 m onder de houten vloer, UTP door de vloer tot ±1,5 m erboven: samen maar ±3 m → spanningsval over de kabel verwaarloosbaar (DHT ±1,5 mA). Nieuwe verdachte: de **4G-router** staat op ±0,5 m van de sense box (zendt ook 's nachts, bv. updates/keepalives); in Zarlardinge werkt dezelfde opstelling zonder router ernaast. Test: router (of sense box) een nacht 1–2 m verder; daarnaast de 3,3 V-bron in de controller meten (5V-PTC, regelaar).
- [ ] **Dauwpuntbeveiliging weer AAN** in `/settings` zodra de DHT22 weer meet (14/12 uitgezet door Filip: de DHT22 viel uit om ±03:10 en de beveiliging rekende met een verouderd dauwpunt → setpoint 7,2 °C).
- [ ] **DHT22 terug aan de praat:** RJ45 aan de RoomSense uit/in, of de sensor vervangen. 12–14/12: met de nieuwe voeding (5 V/2 A, geen brownouts meer) hield hij het ±37 u vol, daarna weer vast → waarschijnlijk de sensor zelf.
- [ ] **Shelly Plug** op de voeding van de controller (Wi-Fi op de 4G-router) → meteen een power cycle: komt de DHT22 terug?
- [ ] **Meten** (multimeter, mini-scoop single shot, trigger onder ± 3,2 V): 5 V aan de devkit, vóór en ná de 5V-PTC, 3,3 V aan de DHT-pin, onder normale belasting (Wi-Fi, relais aan/uit).
- [ ] **Zwaardere voeding** plaatsen (B3).
- [ ] Pas daarna, als noodoplossing: **PCB-snede + relais 3** (snede in de 3V3-baan tussen het UART-3V3-pad en het 3v3-pinnetje; COM aan de UART-kant, NC aan het 3v3-pinnetje; herstelbaar maken en nameten). Daarna `/dht_reset` testen.
- [ ] **CV AAN-kant testen** (setpoint boven de kamertemperatuur).
- [ ] **SCD41** meebrengen en op de I2C-header aansluiten (SDA–SCL–GND–3V3, nooit 5 V, 10–20 cm van de controller); code pas in v1.18.
- [x] **2 extra DS18B20's** (CV-aanvoer, SWW-aanvoer) geplaatst op 11/12. Nog afwerken: waterdicht, verbindingsprintje, isolatiestrips.
- [ ] Bedrading afwerken (kabelgootjes), isolatie onderaan de boiler bijwerken, hysterese-defaults evalueren (1,0 °C CV, 5,0 °C SWW).

## B5. DS18B20-sensoren (vanaf 11/12/2026)

Naam en rol horen sinds v1.23 bij het **adres** (zie `/settings`). Bij twijfel: adres vergelijken met deze tabel of met `bin/Sjalay_config_*.json`, of de sensor in de hand opwarmen. **Nooit op gevoel herbenoemen** (11/12: Living en SWW-aanvoer per vergissing omgewisseld → de verwarming regelde op een leiding). Controle in de Sheet: "Kamer" (C) volgt de DHT22 (K) op ±0,5 °C.

| Nr | Adres | Naam | Rol |
|---|---|---|---|
| 1 | `28F4D303000080A4` | Boilerpomp | SWW-aanvoer (leiding naar de boiler) |
| 2 | `2881BF07000080E9` | Ketelpomp | CV-aanvoer (naar de radiatoren, 42–58 °C bij verwarmen) |
| 3 | `2821DD0300008029` | Boiler | Boiler (stuurt relais 2) |
| 4 | `28FF601EA71501B5` | Kelder | Kelder |
| 5 | `28FF6929A7150188` | Living | **Kamer** (in de RoomSense, stuurt de verwarming) |

**Later:** landingspagina testen met een echte gast; wintertest van de vorstbeveiliging; eventueel Shelly Flood (waterlek) en H&T.
