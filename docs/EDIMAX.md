# Edimax SP-2101W als stopcontact van een pixel

Oude wifi-plug (V1.0, 2014, firmware 1.03, 16 A, energiemeting). Vanaf sketch **v1.30** bruikbaar zoals een Shelly, zonder app of cloud. **Firmware niet updaten:** nieuwere versies vragen een andere login (digest).

**Bestemming:** percolator in de keuken van de Sjalay, pixel 4 "Koffie", automatisch uit na 45 min. Niet voor zware, lange belastingen (auto laden, klassieke droogkast).

## 1. Instellen in de controller (`/settings`)

1. **Aantal pixels** 4 → **5**, opslaan (de controller herstart).
2. Pixel 4: naam `Koffie`, stopcontact **`E192.168.50.15:Koffie`** (de **E** = Edimax), **Automatisch uit na** `45` min. Opslaan.
3. Config downloaden en in `bin/` bewaren.

"Automatisch uit" bestaat voor elke pixel vanaf 1, ook met Shelly's (0 = nooit).

## 2. Gedrag

- Knop op de webpagina → de plug schakelt meteen.
- **Zwarte knop op de plug** → de controller volgt binnen ± 1 minuut; de tijd voor "automatisch uit" loopt vanaf dat moment.
- Lukt het uitschakelen niet (wifi weg), dan probeert de controller het elke minuut opnieuw tot de plug "uit" meldt.
- Na een herstart van de controller begint de tijd opnieuw te lopen.
- **Gemak, geen brandbeveiliging:** zonder controller of wifi gaat hij niet vanzelf uit.
- Led bij de schakelaar groen = stopcontact aan. Onderste led traag groen = wifi in orde, geen cloud (normaal).

## 3. De plug op een ander wifi zetten

Neem een Mac met Terminal. `%` = de Mac, `#` = de plug.

1. **Reset** minstens 10 s inhouden; wachten tot de onderste led traag rood knippert.
2. Mac op het netwerk `EdiPlug.Setup` (open). Browser: `http://192.168.20.3:10000/tnb2` (login van het etiket) → `OK`.
3. Terminal: `nc 192.168.20.3 1355`, wachten op `#`.
4. Plakken, met naam, kanaal (2,4 GHz) en BSSID (hoofdletters, zonder `:`) van het wifi:

```
nvc set Device.LAN.2G.Repeater.SSID <WIFI-NAAM>
nvc set Device.LAN.2G.Repeater.MAC.Address <BSSID>
nvc set Device.LAN.2G.Repeater.Channel <KANAAL>
nvc set Device.LAN.2G.Repeater.Band BGN
nvc set Device.LAN.2G.Repeater.Security.Mode WPAPSK
nvc set Device.LAN.2G.Repeater.Security.WPAPSK.CipherSuite WPA2AES
nvc set Device.LAN.2G.Repeater.Security.WPAPSK.PSKFormat Passphrase
nvc set Device.LAN.Client.Static.IPAddress 192.168.50.15
nvc set Device.LAN.Client.Static.NetMask 255.255.255.0
nvc set Device.LAN.Client.Static.Gateway 192.168.50.1
nvc set Device.LAN.Client.Static.DNS1 192.168.50.1
nvc set Device.LAN.Client.Static.DNS2 8.8.8.8
nvc set Device.LAN.Client.Mode FIXED
nvc set Device.Test.HiddenPage.Enable ON
nvc set Device.LAN.2G.APMode LiteRepeater
```

5. Wachtwoord: `read -r K`, Enter, wifiwachtwoord typen, Enter. Daarna `nvc set Device.LAN.2G.Repeater.Security.WPAPSK.Key "$K"`.
6. **`nvc commit`** (anders is alles weg na een herstart), 10 s wachten, `reboot`, 3 min wachten.
7. Werkt alles: telnet dichtzetten (huurders zitten op hetzelfde wifi): `/tnb2` openen, `nc 192.168.50.15 1355`, `nvc set Device.Test.HiddenPage.Enable OFF`, `nvc commit`, `reboot`. Nakijken of `/tnb2` daarna niets meer opent (nog niet getest).

Nog niet geweten: volgt de plug als de router van **kanaal** wisselt? Veiligst: vast kanaal op de MR600.

**Meting enkel met een juiste klok (gevonden 23/12).** Zonder tijd (na een start staat de klok op 1 januari) geeft de plug altijd 0 A / 0 W, zonder foutmelding, zelfs met een waterkoker. Na `date -s "JJJJ-MM-DD uu:mm:ss"` via telnet mat hij meteen ± 8,0 A / 1760 W. Die tijd is weg na een herstart. **Nog op te lossen:** met het vaste IP haalt de plug geen tijd van het internet (vermoedelijk DNS). Schakelen, de knop volgen en "automatisch uit" werken zonder klok; de webpagina toont dan 0 W.

## 4. Protocol

`POST http://<ip>:10000/smartplug.cgi`, basic auth met de fabriekslogin. Getest op 23/12/2026 met `curl` op de echte plug: schakelen (`OK`), toestand opvragen (`Device.System.Power.State` met `get` → `ON`/`OFF`) en vermogen uitlezen.

```
<?xml version="1.0" encoding="UTF8"?><SMARTPLUG id="edimax"><CMD id="setup"><Device.System.Power.State>ON</Device.System.Power.State></CMD></SMARTPLUG>
```
