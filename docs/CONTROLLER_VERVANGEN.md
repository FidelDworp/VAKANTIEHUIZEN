# Een defecte controller vervangen

Stap voor stap, zonder programmeerkennis. Reken op een halfuur. Je hebt **geen** Arduino-software nodig.

Werkt het ergens niet, stop dan en vraag het aan Filip (of aan Claude, met een foto of de foutmelding).

---

## Wat je nodig hebt

- Een **nieuwe ESP32-C6-devkit met 16 MB**, hetzelfde type als de oude (QSZNTEC / DOIT ESPC6-32, twee USB-C-poorten: "UART" en "USB"). Een bord met 4 MB werkt **niet**.
- Een **USB-C-kabel die data doorgeeft** (niet enkel een laadkabel).
- Een **laptop met Google Chrome of Microsoft Edge** (Safari werkt niet).
- Uit de GitHub-repo **FidelDworp/VAKANTIEHUIZEN**, map `bin/`, deze twee bestanden (klik erop → knop "Download raw file"):
  - de firmware: `ESP32-C6_VAKANTIEHUIZEN_CONTROLLER_v…_VOLLEDIG.bin` (de nieuwste versie);
  - het configbestand van het huis: `Sjalay_config_….json` of `Ysermonde_config_….json`.
- Het **Wi-Fi-wachtwoord** van het huis. Voor Ysermonde ook het **login-wachtwoord** van de controller.

---

## 1. Oude controller eruit

1. **Stroom eraf**: haal de voedingsstekker van de controller uit.
2. **Neem een foto** van de controller op het shield (de printplaat eronder), zodat je weet hoe hij erop zat.
3. Trek de devkit voorzichtig recht uit het shield.

## 2. Firmware op de nieuwe devkit zetten

1. Steek de USB-C-kabel in de poort **"UART"** van de nieuwe devkit en in de laptop.
2. Open in Chrome **https://espressif.github.io/esptool-js/**.
3. Klik **Connect**, kies de poort in de lijst (iets met "USB" of "usbmodem") en klik **Verbinden**. Er moet "ESP32-C6" verschijnen.
   - Lukt dat niet: hou de knop **BOOT** op de devkit ingedrukt, druk kort op **RESET**, laat BOOT los en probeer opnieuw.
4. Bij **Flash Address** staat `0x0` (laat dat zo). Kies bij **Choose a file** het bestand `…_VOLLEDIG.bin`.
5. Klik **Program** en wacht tot de voortgang klaar is en de tekst stopt (±1 minuut).
6. Kabel eruit.

## 3. Nieuwe controller plaatsen en opstarten

1. Steek de devkit in het shield, **zoals op je foto**.
2. Stroom erop (voedingsstekker terug in).
3. Wacht een halve minuut.

## 4. Wi-Fi instellen

De nieuwe controller kent het Wi-Fi nog niet en maakt zijn eigen netwerk.

1. Verbind je gsm of laptop met het Wi-Fi-netwerk **"Vakantiehuis-Setup"** (open, geen wachtwoord).
2. Er opent vanzelf een pagina. Zo niet: surf naar **http://192.168.4.1/settings**.
3. Vul **enkel** in:
   - **Room-naam**: `Sjalay` of `Ysermonde`;
   - **Wi-Fi SSID** en **Wi-Fi wachtwoord** van het huis;
   - **mDNS-naam**: `sjalay` of `ysermonde`.
4. Klik **Opslaan & herstart** (onderaan).
5. Verbind je gsm of laptop terug met het **gewone Wi-Fi van het huis**.

## 5. Alle instellingen terugzetten

1. Surf naar **http://sjalay.local/settings** of **http://ysermonde.local/settings**.
   - Werkt dat niet: zoek het IP-adres van de controller in de app of website van de router (toestel "esp32c6" of met de naam van het huis) en surf naar `http://<dat-adres>/settings`.
2. Helemaal onderaan, bij **Configuratie bewaren → Terugzetten**: klik **Bestand kiezen** en kies het configbestand van het huis.
3. Er verschijnt een lijst met alle instellingen. Kijk één ding na: **"Vast IP"** moet het adres van dit huis zijn (Sjalay `192.168.50.10`, Ysermonde `192.168.30.90`).
4. Klik **"Deze … instellingen terugzetten"** en bevestig. De controller herstart.
5. Wacht een halve minuut en surf naar **http://sjalay.local/** of **http://ysermonde.local/**.

**Wachtwoorden en de Wi-Fi-naam staan niet in het configbestand en worden niet overschreven.** De Wi-Fi blijft dus werken zoals je hem in stap 4 instelde.

## 6. Login opnieuw instellen (enkel Ysermonde)

1. Op de Wi-Fi van het huis: **/settings** → **Login wachtwoord** invullen → **Opslaan & herstart**.
2. De gebruikersnaam staat er al (die kwam mee met het configbestand).

## 7. Controleren

- De **landingspagina** toont de temperatuur en de lampen; een lamp aan- en uitzetten werkt.
- Op **/advanced** staat onderaan de firmwareversie, en bij "Controller" een IP-adres en "DNS".
- Binnen 5 minuten komt er een nieuwe rij van dit huis in de Google Sheet `*R-VAKANTIEHUIZEN_Log` (of vraag Filip om te kijken).
- **Sjalay:** staat de verwarming op Automatisch? (Zet de landingspagina vanzelf goed.)

Klaar. Laat Filip weten dat de controller vervangen is, zodat hij later de nieuwe config downloadt.

---

## Als het niet lukt

| Probleem | Oplossing |
|---|---|
| Chrome vindt de devkit niet | Andere USB-C-kabel (veel kabels laden enkel op); poort **"UART"** gebruiken; BOOT + RESET (stap 2.3) |
| "Vakantiehuis-Setup" verschijnt niet | 1 minuut wachten; stroom eraf en terug erop |
| Na stap 4 geen verbinding met het Wi-Fi van het huis | Wachtwoord fout getypt: na een halve minuut verschijnt "Vakantiehuis-Setup" opnieuw, stap 4 herhalen |
| Na het terugzetten onbereikbaar | Het vaste IP past niet bij het netwerk. Surf naar het vaste IP uit het configbestand; lukt dat niet: Filip bellen |
| Een sensor heeft de verkeerde naam | `/settings` → bij "DS18B20" de juiste naam en rol kiezen → Opslaan |
| Ysermonde vraagt een login die je niet kent | Filip bellen |
