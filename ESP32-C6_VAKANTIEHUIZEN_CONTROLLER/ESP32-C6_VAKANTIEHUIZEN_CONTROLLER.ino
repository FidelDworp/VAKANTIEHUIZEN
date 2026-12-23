// ============================================================================
// VAKANTIEHUIZEN CONTROLLER — v1.30 — 23 dec 2026
// In Recht: Remote bediening WOLF-ketel (F/CNK/U-25) + SWW-boiler (CB-155) — vakantiehuis
// Sjalay, Recht — via ESP32-C6 + RoomSense shield + 4G (Telenet ONE / Archer MR600)
// Filip Delannoy — Zarlar thuisautomatisering
//
// PARTITIETABEL: Compileer met "partitions.csv" (16 MB) in de schetsmap:
//   nvs (20 KB) / otadata (8 KB) / app0 (6 MB) / app1 (6 MB) / spiffs (~3,9 MB)
// Arduino IDE: Board = ESP32C6 Dev Module, Flash Size = 16MB,
//              Partition Scheme = Custom (partitions.csv), USB CDC On Boot = DISABLED (sinds v1.9)
//              Seriële monitor en flashen via de USB-C-poort "UART" (115200 baud); de poort
//              "USB" (IO12/IO13) wordt niet meer gebruikt. Bediening en updates via OTA (/update).
//
// Versiegeschiedenis: docs/VERSIEGESCHIEDENIS.md. Documentatie: README.md en docs/.
// Versienummers tellen vanaf v1.19 gewoon door (geen letterversies meer).
// Huidige versie v1.30: Edimax SP-2101W als stopcontact van een pixel ("E" voor het IP in /settings, bv.
//   E192.168.50.15:Koffie): schakelen, meten en de knop op de plug volgen (elke minuut). Nieuw per pixel (vanaf 1):
//   "automatisch uit na ... min" (0 = nooit), ook voor Shelly's.
// v1.29: verbruik per dag (v1.25) wordt nu echt in NVS bewaard (eigen begin/end; de globale
//   preferences is buiten setup en handlers gesloten). Zonder deze fix begon "vandaag" na elke herstart op 0.
// v1.28: /advanced met dezelfde symbolen als de landingspagina: weekschema van de Proliphix
//   (🌅 ☀️ 🌆 🌙 in de koppen, temperaturen als 18° / 18,5°, huidig blok met ✋/🔒, volgend blok met ⏭),
//   groepstitels 🔥 Verwarming, 🚿 SWW, 💡 Verlichting, ⚡ Energie, 🛏 Bed-modus, pixel 0 🔄 AUTO / ✋ MANUEEL.
// v1.27: begintijd van het volgende schemablok werd afgekapt in /json (buffer 24 tekens:
//   1380 -> 13, getoond als 0:13 i.p.v. 23:00). Nu apart weggeschreven.
// v1.26: schemaregel van de Proliphix staat nu in de verwarmingskaart (tussen temperatuur
//   en schuif), in de kaartkleur; temperaturen op de landingspagina met decimale komma (21,2°).
// v1.25: landingspagina taalloos. Energiekaart in twee helften: stroom (W in groen/oranje/rood)
//   en gas (vlam in kleur als het gas brandt), elk met het verbruik van vandaag en gisteren (dagwissel volgens
//   de klok van de digitale meter, beginstanden in NVS). Met Proliphix: schemaregel met symbolen
//   (huidig blok + setpoint, volgende blok + begintijd + setpoint), knop "terug naar schema" = ↩.
// v1.24: DHT22 langer dan 15 min stil -> dauwpunt onbekend (beveiliging gepauzeerd, geen oude
//   waarde meer in /json). Google-POST wacht 10 s; te late antwoorden apart geteld. Herstarts van de Proliphix
//   worden geteld in NVS (geen mail meer); "Proliphix antwoordt niet" al na 10 min.
// v1.23: DS18B20-namen en -rollen blijven bij hun sensor (adres). Herscan houdt bekende sensoren
//   op hun nummer, nieuwe komen achteraan, ontbrekende blijven staan ("geen antwoord", knop vergeten).
//   /settings toont per sensor adres, temperatuur en status. Config terugzetten koppelt namen/rollen via het adres.
// v1.22: /json in de nieuwe groepsvolgorde van de Sheet (Apps Script v1.9): verwarming living,
//   kamers en klimaat, SWW, energie, verlichting, P1-details, diagnose. Sleutels ongewijzigd; "x" (DS count) weg.
//   DS-rollen hernoemd: ketelpomp -> CV-aanvoer, retour -> SWW-aanvoer (NVS-sleutels ds_pump/ds_return blijven).
// v1.21: verbruik lampen via de Shelly-stopcontacten (Gen2/Gen3: /rpc/Switch.GetStatus, Gen1:
//   /meter/0): elke minuut vermogen (W) en Wh-teller per Shelly; de controller telt de TOENAMES op per lamp
//   (een Shelly-teller die na een stroomonderbreking op 0 springt, kost dus niets), NVS om het kwartier
//   en vóór een herstart, knop "op 0". /advanced blok "Verbruik lampen"; /json "pw" (W) en "kwh".
// v1.20: Proliphix-uptime (OID 2.1.1) juist gelezen: deze firmware geeft "u:mm:ss" (bv. 3:56:07),
//   niet seconden zoals de API zegt. Vroeger las de sketch daar 3 s uit -> vals alarm "Proliphix is herstart".
// v1.19: branduren-teller: tijd dat relais 1 OF relais 2 aan staat (ketel werkt), bewaard
//   in NVS (om het kwartier en vóór elke geplande herstart); /advanced "op 0" met datum van de browser;
//   /json "bu" (minuten; met Proliphix = zijn eigen teller) -> Sheet-kolom Branduren (Apps Script v1.6).
// v1.18-v1.18h: Proliphix-koppeling (Ysermonde), /advanced geordend, OTA-beveiliging, verhuurperiodes,
//   waarschuwingsmails, /json in Sheet-volgorde.
// v1.18: verwarming via de web-API van een Proliphix-thermostaat (Ysermonde) i.p.v. relais 1
//   (standaard; zonder Proliphix-IP blijft het relais regelen, zoals in de Sjalay). Zie docs/PROLIPHIX.md.
// v1.17: config terugzetten (/settings -> "Terugzetten": bestand kiezen, voorbeeld, bevestigen).
// v1.16: config-export /config.json (alle NVS-instellingen met label, in de volgorde van /settings).
// v1.15: instelbare login (digest) voor port forwarding (zie docs/TECHNIEK.md §10).
// ----------------------------------------------------------------------------

// Verplicht voor ESP32-C6 (RISC-V) in Arduino IDE — zonder dit werkt Serial niet correct
#define Serial Serial0

#include <WiFi.h>
#include <DNSServer.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Update.h>
#include <time.h>
#include <Preferences.h>
#include <string.h>
#include <nvs.h>
#include <nvs_flash.h>
#include "esp_cpu.h"                 // v1.10: klokteller voor de DHT22-uitlezing
#include "driver/gpio.h"             // v1.10: gpio_get_level
#include "hal/usb_serial_jtag_ll.h"  // v1.9: USB-functie van IO12/IO13 uitschakelen

// v1.9: IO12/IO13 (USB D-/D+) zijn op het shield gewone pinnen (IO13 = I2C SDA). Met USB CDC aan kan dat niet.
#if ARDUINO_USB_CDC_ON_BOOT
#error "VAKANTIEHUIZEN: zet in de Arduino IDE Tools -> USB CDC On Boot op Disabled (seriele monitor via de poort UART)"
#endif

// Typen die in functieparameters voorkomen: hier bovenaan, vóór de eerste functie, omdat de
// Arduino IDE daar automatisch de prototypes invoegt (v1.14a).
struct NvsNs { char name[16]; size_t used; };

// v1.16: labels voor de config-export, in de volgorde van /settings. Sleutel eindigend op '*' = reeks
// (sleutel + volgnummer, label met %d). Soort: 's' gewoon, 'x' geheim (***), 'f' float (blob van 4 bytes).
// Terugzetten (v1.17), hoe opslaan: 'b' bool, 'i' int, 'c' uchar, 'f' float, 's' tekst, '-' niet terugzetten
// (geheimen, Wi-Fi-naam, DS18B20-adressen/aantal: die vult de controller zelf in).
// Nieuwe NVS-sleutel? Hier één regel toevoegen. Ontbreekt hij, dan komt hij achteraan met "(geen label)".
struct CfgLabel { const char* key; const char* label; char kind; char rt; };
const CfgLabel CFG_LABELS[] = {
  {"room_id",       "Room-naam", 's', 's'},
  {"wifi_ssid",     "Wi-Fi SSID", 's', '-'},
  {"wifi_password", "Wi-Fi wachtwoord", 'x', '-'},
  {"static_ip",     "Vast IP (leeg = DHCP)", 's', 's'},
  {"mdns_name",     "mDNS-naam", 's', 's'},
  {"f_heat",        "Verwarming aanwezig (1 = ja)", 's', 'b'},
  {"f_sww",         "SWW-boiler aanwezig (1 = ja)", 's', 'b'},
  {"dew_margin",    "Dauwpuntmarge (graden C)", 'f', 'f'},
  {"dew_en",        "Dauwpuntbeveiliging (1 = aan)", 's', 'b'},
  {"hyst_cv",       "Hysterese verwarming (graden C)", 'f', 'f'},
  {"hyst_sww",      "Hysterese SWW (graden C)", 'f', 'f'},
  {"heat_min",      "Minimum kamer-setpoint (graden C)", 's', 'i'},
  {"sww_min",       "Minimum boiler-setpoint (graden C)", 's', 'i'},
  {"ldr_dk2",       "LDR donker-drempel (0-100, donker onder)", 's', 'i'},
  {"ldr_dark",      "LDR donker-drempel, oude schaal (voor v1.7, niet meer gebruikt)", 's', '-'},
  {"pixels_num",    "Aantal pixels", 's', 'i'},
  {"gas_url",       "Google Script-URL", 's', 's'},
  {"p1_ip",         "HomeWizard P1 IP", 's', 's'},
  {"heat_via",      "Verwarming via (0 = Proliphix, 1 = relais 1)", 's', 'i'},
  {"plx_ip",        "Proliphix IP[:poort] (leeg = relais 1)", 's', 's'},
  {"plx_user",      "Proliphix gebruiker", 's', 's'},
  {"plx_pass",      "Proliphix wachtwoord", 'x', '-'},
  {"plx_rb",        "Proliphix: getelde herstarts (niet teruggezet)", 's', '-'},   // v1.24
  {"en_day",        "Energie per dag: huidige dag (jjmmdd, niet teruggezet)", 's', '-'},   // v1.25
  {"en_i0",         "Energie per dag: afname bij het begin van de dag (kWh, niet teruggezet)", 'f', '-'},
  {"en_g0",         "Energie per dag: gas bij het begin van de dag (m3, niet teruggezet)", 'f', '-'},
  {"en_yi",         "Energie per dag: afname gisteren (kWh, niet teruggezet)", 'f', '-'},
  {"en_yg",         "Energie per dag: gas gisteren (m3, niet teruggezet)", 'f', '-'},
  {"plx_rbt",       "Proliphix: laatste herstart (lokale tijd, s sinds 1970, niet teruggezet)", 's', '-'},
  {"plx_rbs",       "Proliphix: herstarts geteld sinds (lokale tijd, s sinds 1970, niet teruggezet)", 's', '-'},
  {"bu_sec",        "Branduren-teller (s, niet teruggezet)", 's', '-'},   // v1.19
  {"bu_rst",        "Branduren: laatste reset (s sinds 1970, niet teruggezet)", 's', '-'},
  {"lw_px",         "Verbruik lampen per pixel (Wh, niet teruggezet)", 's', '-'},   // v1.21
  {"lw_rst",        "Verbruik lampen: laatste reset (s sinds 1970, niet teruggezet)", 's', '-'},
  {"sheets_min",    "Sheets-interval (min)", 's', 'i'},
  {"au_user",       "Login gebruikersnaam", 's', 's'},
  {"au_pass",       "Login wachtwoord", 'x', '-'},
  {"au_ext",        "Landingspagina van buitenaf open (1 = ja)", 's', 'b'},
  {"pixel_nick_*",  "Pixel %d: naam", 's', 's'},
  {"shelly_*",      "Pixel %d: Shelly's (ip:naam)", 's', 's'},
  {"poff_*",        "Pixel %d: automatisch uit na (min, 0 = nooit)", 's', 'i'},   // v1.30
  {"ds_count",      "DS18B20: aantal geregistreerd", 's', '-'},
  {"ds_addr_*",     "DS18B20 %d: adres", 's', '-'},
  {"ds_nick_*",     "DS18B20 %d: naam", 's', 's'},
  {"ds_primary",    "Primaire sensor (kamer), nummer", 's', 'i'},
  {"ds_boiler",     "Boilersensor, nummer (-1 = geen)", 's', 'i'},
  {"ds_cellar",     "Keldersensor, nummer (-1 = geen)", 's', 'i'},
  {"ds_pump",       "CV-aanvoersensor, nummer (-1 = geen)", 's', 'i'},
  {"ds_return",     "SWW-aanvoersensor, nummer (-1 = geen)", 's', 'i'},
  {"heat_sp",       "Bediening: kamer-setpoint (graden C)", 's', 'i'},
  {"heat_auto",     "Bediening: verwarming automatisch (1 = ja)", 's', 'b'},
  {"relay_man",     "Bediening: relais 1 handmatig aan", 's', 'b'},
  {"boiler_sp",     "Bediening: boiler-setpoint (graden C)", 's', 'i'},
  {"sww_auto",      "Bediening: SWW automatisch (1 = ja)", 's', 'b'},
  {"relay2_man",    "Bediening: relais 2 handmatig aan", 's', 'b'},
  {"pixel_mode_0",  "Bediening: pixel 0-modus (0 AUTO, 1 MANUEEL)", 's', 'i'},
  {"pixel0_man_on", "Bediening: pixel 0 handmatig aan", 's', 'b'},
  {"pixel_on_*",    "Bediening: pixel %d aan", 's', 'b'},
  {"neo_r",         "Bediening: kleur rood (0-255)", 's', 'c'},
  {"neo_g",         "Bediening: kleur groen (0-255)", 's', 'c'},
  {"neo_b",         "Bediening: kleur blauw (0-255)", 's', 'c'},
  {"fade_duration", "Bediening: faden (s)", 's', 'i'},
  {"light_on_min",  "Bediening: licht na beweging (min)", 's', 'i'},
  {"bed_state",     "Bediening: bed-modus aan", 's', 'b'},
};
const int CFG_LABELS_N = sizeof(CFG_LABELS) / sizeof(CFG_LABELS[0]);   // NVS-naamruimte + gebruikte vakjes (/advanced)

// v1.9: maak IO12/IO13 los van de ingebouwde USB-PHY (pad uit, interne pull-ups uit)
void releaseUsbPins() {
  usb_serial_jtag_pull_override_vals_t none = {};   // dp_pu = dp_pd = dm_pu = dm_pd = false
  usb_serial_jtag_ll_phy_enable_pull_override(&none);
  usb_serial_jtag_ll_phy_enable_pad(false);
}

// v1.10: OTA-toestand
char ota_err[112] = "";   // v1.18c: 64 -> 112 (langere uitleg)                 // eerste foutmelding van de laatste upload
bool ota_done = false;                  // laatste upload correct afgerond (Update.end OK)
volatile unsigned long ota_restart_at = 0;   // millis() waarop herstart moet volgen (0 = geen)

String getJSON();   // v1.9: voorwaartse declaratie (wordt gebruikt vóór de definitie verderop)
#include <OneWireNg_CurrentPlatform.h>  // C6-compatibel 1-Wire (vervangt OneWire+DallasTemperature)
#include <Adafruit_NeoPixel.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ESPmDNS.h>

#define VH_VERSION "1.30"

// ============== PIN DEFINITIONS (actief) ==============
#define DHT_PIN      6   // IO6  - DHT22 data
#define ONE_WIRE_PIN 3   // IO3  - DS18B20 OneWire
#define LDR_ANALOG   1   // IO1  - LDR1 analog (10k pull-up naar 3V3)
#define PIR_MOV1     5   // IO5  - PIR MOV1 (LOW = beweging)
#define RELAY_PIN   10   // IO10 - Relais 1 -> WOLF ketel E1-ingang
#define RELAY2_PIN   2   // IO2  - Relais 2 -> SWW-laadpomp (230V, via 4-relaismodule)
#define PIXEL_PIN    4   // IO4  - NeoPixel / Powerpixels data
// IO15 blijft vrije reserve (was hiervoor gepland voor relais 2, IO2 gekozen i.p.v.
// omwille van fysieke bedradingsgemak naast IO10 op de shield).

// LET OP: pas dit aan als jouw relaismodule actief-HOOG is (signaal HIGH = relais dicht)
#define RELAY_ACTIVE_LOW true
inline void setRelay(bool on) {
  digitalWrite(RELAY_PIN, on ? (RELAY_ACTIVE_LOW ? LOW : HIGH) : (RELAY_ACTIVE_LOW ? HIGH : LOW));
}
inline void setRelay2(bool on) {
  digitalWrite(RELAY2_PIN, on ? (RELAY_ACTIVE_LOW ? LOW : HIGH) : (RELAY_ACTIVE_LOW ? HIGH : LOW));
}
// v1.5/v1.6: relais 3 (IO19) schakelt de sensor-3V3-rail (DHT22 + T-Bus + RoomSense). NC-contact:
// onbekrachtigd (false) = rail gevoed (fail-safe); bekrachtigd (true) = rail zonder voeding.
#define RELAY3_PIN  19   // IO19 - Relais 3 -> DHT22 voeding (reset bij vastlopen)
inline void setRelay3(bool on) {
  digitalWrite(RELAY3_PIN, on ? (RELAY_ACTIVE_LOW ? LOW : HIGH) : (RELAY_ACTIVE_LOW ? HIGH : LOW));
}

// ============== SENSOR HEALTH THRESHOLDS ==============
#define SENSOR_TEMP_MIN -10.0f  // °C — onder = sensor defect (kamer); v1.11: was 5,0 en blokkeerde de vorstbeveiliging
#define SENSOR_TEMP_MAX 40.0f   // °C — boven = sensor defect (kamer)
#define SENSOR_HUMI_MIN  10     // %  — onder = sensor defect
#define SENSOR_HUMI_MAX  99     // %  — boven = sensor defect
#define SENSOR_BOILER_MIN -10.0f // °C — onder = boilersensor defect; v1.11: was 0,0
#define SENSOR_BOILER_MAX 90.0f // °C — boven = boilersensor defect
#define DS_FAIL_THRESHOLD 3     // opeenvolgende mislukte lezingen vóór "sensor ontbreekt"
#define HEATING_SETPOINT_MAX 30 // bovengrens verwarmings-slider = harde veiligheidsgrens
#define BOILER_SETPOINT_MAX  60 // bovengrens SWW-slider = harde veiligheidsgrens

// v1.10: geen DHT-bibliotheek meer, zie dhtRead22()
OneWireNg_CurrentPlatform ow(ONE_WIRE_PIN, false);

// DS18B20 multi-sensor — max 4 op 1 bus
#define DS_MAX_SENSORS 6
int ds_count = 0;
OneWireNg::Id ds_addrs[DS_MAX_SENSORS];
float temp_ds_arr[DS_MAX_SENSORS];
char ds_nicknames[DS_MAX_SENSORS][48];
int ds_primary = 0;
int ds_boiler = -1;                          // index van de boilersensor, -1 = geen toegewezen
int ds_cellar = -1;                          // v1.4: kelder (enkel monitoring/logging)
int ds_pump   = -1;                          // v1.4: CV-aanvoer (na de ketelpomp, naar de radiatoren; enkel loggen)
int ds_return = -1;                          // v1.4: SWW-aanvoer (naar de boiler; v1.22, vroeger "retour"; enkel loggen)
uint32_t ds_fail_total = 0;                  // v1.4: totaal aantal mislukte DS18B20-lezingen sinds boot
bool ds_valid_this_read[DS_MAX_SENSORS];     // laatste-lezing geldig? (voor UI/json)
int ds_fail_streak[DS_MAX_SENSORS] = {0};    // opeenvolgende mislukte lezingen per sensor

// Sensorwaarden
float temp_dht = NAN, temp_ds = 0, humi = NAN, dew = 0, room_temp = 0;  // DHT: NAN tot eerste geldige meting; daarna laatste geldige waarde vastgehouden

// v1.4 diagnostiek
char reset_reason_txt[32] = "?";
uint32_t boot_count = 0;
bool dht_ok = false;                  // laatste DHT22-lezing geldig?
bool dht_ever_valid = false;          // sinds boot al ooit een geldige meting?
uint32_t dht_fail_streak = 0;         // opeenvolgende mislukte lezingen (v1.10: 32-bit, bleef op 65535 steken)
uint32_t dht_fail_total = 0;          // totaal mislukte lezingen sinds boot
uint32_t dht_reinit_count = 0;        // aantal keren de DHT-pin opnieuw ingesteld (v1.10; was dht.begin())
unsigned long dht_last_valid_ms = 0;  // millis() van laatste geldige meting
#define DHT_REINIT_AFTER   5          // opeenvolgende fouten vóór herinit van de pin
#define DHT_FALLBACK_MAX_AGE_MS 300000UL  // DHT22 als kamer-terugval enkel als laatste meting < 5 min oud
uint32_t sheets_fail_total = 0;       // mislukte Google-POSTs sinds boot
uint32_t sheets_slow_total = 0;       // v1.24: POST verstuurd, maar antwoord kwam niet binnen 10 s (rij staat meestal wel in de Sheet)
bool dew_valid = false;               // v1.24: dauwpunt bruikbaar (DHT22 gaf < DEW_STALE_MS geleden een geldige meting)
#define DEW_STALE_MS (15UL * 60000UL)  // v1.24
unsigned long sheets_last_ms = 0;     // duur van laatste POST (ms)

// v1.5 dauwpuntbeveiliging aan/uit (standaard aan = oud gedrag)
bool dew_enabled = true;

// v1.5 broodkruimel: laatste fase in RTC-geheugen (overleeft software-/watchdogherstart, niet power-on)
enum Stage : uint8_t { STG_IDLE = 0, STG_WIFI, STG_PIR, STG_PIX, STG_SHELLY, STG_DHT, STG_DS,
                       STG_HEAT, STG_SWW, STG_POST, STG_CRASH, STG_OTA, STG_SET, STG_DHTPW, STG_P1, STG_PLX, STG_COUNT };
const char* const STAGE_NAMES[STG_COUNT] = { "IDLE", "WIFI", "PIR", "PIX", "SHELLY", "DHT", "DS",
                                             "HEAT", "SWW", "POST", "CRASH", "OTA", "SET", "DHTPW", "P1", "PLX" };
#define RTC_MAGIC 0xA55A1507UL
RTC_NOINIT_ATTR uint32_t rtc_magic;
RTC_NOINIT_ATTR uint8_t rtc_stage;
inline void setStage(uint8_t st) { rtc_stage = st; }

// v1.5 DHT22 power cycle (relais 3)
enum DhtPcState : uint8_t { PC_IDLE = 0, PC_OFF, PC_WARMUP, PC_CHECK };
#define DHT_PC_TRIGGER_FAILS  6          // opeenvolgende fouten vóór een power cycle
#define DHT_PC_OFF_MS         5000UL     // voeding uit
#define DHT_PC_WARMUP_MS      3000UL     // opwarmen na inschakelen
#define DHT_PC_CHECK_READS    3          // lezingen (om de 5 s) om te slagen
#define DHT_PC_CHECK_MAX_MS   30000UL    // veiligheidsnet voor de controlefase
#define DHT_PC_FAST_RETRY_MS  300000UL   // min. 5 min tussen de eerste pogingen
#define DHT_PC_SLOW_RETRY_MS  3600000UL  // daarna max. 1 per uur
#define DHT_PC_FAST_ATTEMPTS  3
uint8_t dhtpc_state = PC_IDLE;
bool ds_after_pc = false;   // v1.6: eerstvolgende DS-lezing na power cycle -> 85,0 °C (power-on) negeren
unsigned long dhtpc_t = 0;               // start van de huidige fase
unsigned long dhtpc_last_end = 0;        // einde van de laatste poging
bool dhtpc_ever = false;                 // al een poging gedaan sinds boot?
bool dhtpc_manual = false;               // handmatig aangevraagd (/dht_reset)
uint8_t dhtpc_attempts = 0;              // opeenvolgende mislukte pogingen
uint8_t dhtpc_check_fails = 0;
uint32_t dhtpc_total = 0;                // aantal power cycles sinds boot
float temp_boiler = 0;
int light_ldr = 0;
int mov1_triggers = 0;
char temp_melding[48] = "";
char room_source[40] = "";         // naam van de sensor die room_temp momenteel levert (DS-naam of "DHT22 (fallback)")
char boiler_melding[48] = "";
bool room_temp_reliable = false;   // v1.14c: pas true na de eerste geldige meting (anders bij de opstart 0 °C -> warmtevraag) // false = kamer-DS én DHT22 beide defect -> verwarming geblokkeerd
bool room_temp_fallback = false;   // true = DS18B20 (kamer) uitgevallen, DHT22 neemt het over
bool boiler_temp_reliable = false; // v1.14c: idem // false = geen bruikbare boilersensor -> SWW-pomp geblokkeerd

// v1.12: functies (Sjalay: beide aan; Ysermonde: geen SWW, verwarming naar keuze)
bool feat_heat = true;            // verwarming aanwezig (relais 1)
bool feat_sww  = true;            // SWW-boiler aanwezig (relais 2)

// Verwarmingslogica / relais 1 (WOLF E1)
bool heating_auto = false;        // false = handmatige modus (default, voor test zonder sensoren)
bool relay_manual = false;        // gewenste relaisstaat in handmatige modus
int heating_setpoint = 20;        // gewenste temp in automatische modus (5-30)
float dew_margin = 2.0;           // dauwpunt-veiligheidsmarge (°C)
bool heating_on = false;          // huidige relaisstaat (= ketelvraag)
float effective_setpoint = 20.0;  // laatst berekende effectieve setpoint (voor display)
float hyst_cv = 1.0;              // hysteresisband verwarming (°C, symmetrisch rond setpoint)

// SWW-logica / relais 2 (laadpomp)
bool sww_auto = false;            // false = handmatige modus (default)
bool relay2_manual = false;       // gewenste relais2-staat in handmatige modus
int boiler_setpoint = 40;         // gewenste boilertemp (sww_min-60)
int heat_min = 5;                 // v1.8: minimum kamer-setpoint (2-25), bewakingsdrempel
int sww_min  = 10;                // v1.8: minimum boiler-setpoint (3-50), bewakingsdrempel
bool sww_on = false;              // huidige relais2-staat
float hyst_sww = 5.0;             // hysteresisband SWW (°C, symmetrisch rond setpoint)

// ============== DUTY-CYCLUS VERWARMING (4u sliding window, 12x20min) ==============
#define DUTY_SLOTS 12
#define DUTY_WINDOW_MS (20UL * 60UL * 1000UL)  // 20 minuten per slot
float duty_slots[DUTY_SLOTS] = {0};
int duty_slot_count = 0;            // aantal gevulde slots (groeit tot 12)
int duty_slot_idx = 0;              // volgende te schrijven slot (circulair)
unsigned long duty_window_start = 0;
unsigned long duty_on_accum_ms = 0;
unsigned long duty_last_tick = 0;

// ============== GOOGLE SHEETS LOGGING ==============
char gas_url[200] = "";           // Apps Script webhook-URL; leeg = uitgeschakeld

// v1.14: HomeWizard P1-meter (lokale API)
char p1_ip[40] = "";              // IP of naam van de dongle; leeg = geen P1

// v1.15: login (digest) en beveiliging bij port forwarding
char auth_user[24] = "";          // leeg = geen login
char auth_pass[40] = "";
bool auth_ext_open = false;       // landingspagina ook van buitenaf zonder login
#define AUTH_REALM      "Vakantiehuis"
#define AUTH_MAX_FAILS  5
#define AUTH_BLOCK_MS   (5UL * 60UL * 1000UL)
#define ACC_OPEN        0         // altijd open (/ver, captive portal)
#define ACC_USER        1         // landingspagina + bediening ervan: open op het eigen netwerk
#define ACC_ADMIN       2         // al de rest: altijd login (als login aan staat)
struct AuthSlot { uint32_t ip; uint8_t fails; unsigned long until; };
AuthSlot auth_slots[8];
uint32_t auth_fail_total = 0;     // foute pogingen sinds boot
uint32_t auth_block_total = 0;    // blokkeringen sinds boot
bool ota_auth_ok = true;          // v1.15: mag de lopende OTA-upload schrijven?
#define P1_POLL_MS   10000UL      // elke 10 s uitlezen
#define P1_STALE_MS  60000UL      // waarden ouder dan 60 s -> null
struct P1Data {
  float w, w1, w2, w3;            // vermogen totaal / L1 / L2 / L3 (W)
  float it1, it2, et1, et2;       // meterstanden afname / injectie, dag (T1) / nacht (T2) (kWh)
  float avg, peak;                // kwartiervermogen, maandpiek (W)
  float u1, u2, u3, i1, i2, i3;   // spanning (V), stroom (A)
  float gas;                      // m³
  float tariff, pfail, wifi;      // tarief 1/2, lange stroomonderbrekingen, Wi-Fi dongle (%)
  char gas_ts[16];                // "yymmddhhmmss" van de gasmeter
};
P1Data p1;
static long plxDays(int y, int m, int d);   // v1.25: verderop gedefinieerd
void p1DayTick();                           // v1.25
static bool p1Fresh();
uint8_t p1_status = 2;            // 0 OK, 1 geen antwoord, 2 niet ingesteld, 3 ongeldige data
unsigned long p1_last_ok = 0, p1_last_try = 0;
int p1_last_code = 0;
uint32_t p1_fail_total = 0, p1_ok_total = 0;
// v1.25: verbruik per dag (landingspagina). Dagwissel volgens de klok van de digitale meter (gas_timestamp).
int32_t en_day = 0;               // huidige dag jjmmdd (0 = nog niet gestart)
float en_i0 = NAN, en_g0 = NAN;   // afname (T1+T2, kWh) en gas (m³) bij het begin van de dag
float en_yi = NAN, en_yg = NAN;   // verbruik gisteren
bool  gas_burn = false;           // gasstand gestegen bij de laatste meterupdate
unsigned long gas_upd_ms = 0;     // millis() van de laatste nieuwe gasstand

// v1.18: Proliphix-thermostaat (Ysermonde). De Proliphix blijft de thermostaat (meet, regelt, schema's,
// vorstbeveiliging); de controller leest hem elke minuut uit en overrulet het setpoint (docs/PROLIPHIX.md).
int  heat_via = 0;                // 0 = Proliphix (standaard), 1 = relais 1. Zonder plx_ip: altijd relais 1
char plx_ip[40]   = "";           // IP[:poort] van de Proliphix; leeg = geen Proliphix
char plx_user[24] = "admin";
char plx_pass[40] = "";
#define PLX_POLL_MS   60000UL     // 1 leesverzoek per minuut (meer verdraagt de Proliphix niet goed)
#define PLX_STALE_MS  (3UL * 60000UL)   // waarden ouder dan 3 min -> onbekend
#define PLX_GAP_MS    1500UL      // pauze na een schrijfactie voor de controle-lezing (API: >= 1 s)
float plx_t = NAN, plx_sp = NAN;  // kamertemp en setpoint (°C)
int plx_hvac = 0;                 // 4.1.2 thermHvacState: 2 uit, 3-5 verwarmt
int plx_sbst = 0;                 // 4.1.9 thermSetbackStatus: 1 schema, 2 hold, 3 override
int plx_mode = 0;                 // 4.1.1 thermHvacMode: 1 Off, 2 Heat, 3 Cool, 4 Auto (enkel gelezen)
int plx_period = 0;               // 4.1.12 thermActivePeriod
uint8_t plx_res = 2;              // 0 OK, 1 geen antwoord, 2 niet ingesteld, 3 ongeldig antwoord, 4 login geweigerd
int plx_last_code = 0;
unsigned long plx_last_ok = 0, plx_next_at = 0;
uint32_t plx_ok_total = 0, plx_fail_total = 0;
volatile int  plx_pend_sp10 = 0;  // te versturen setpoint (tiende °F), 0 = niets
volatile bool plx_pend_sched = false;   // "terug naar schema" versturen
volatile bool plx_pend_hold = false;    // v1.18d: Hold (4.1.9 = 2)
volatile bool plx_pend_clear = false;   // v1.18d: alarmen wissen (4.2.11 / 4.2.13 / 4.2.9 = 3)
// v1.18e: special days (verhuurperiodes): 20 vakjes [dag, maand, jaar, duur, dagtype]; alles 0 = vrij
int16_t plx_sd[20][5];
unsigned long plx_sd_at = 0;      // millis() van de laatste volledige lezing (0 = nog nooit)
uint8_t plx_sd_need = 0;          // nog te lezen helften (2 = 1-10 en 11-20), telkens in de minuutlezing
volatile int8_t plx_pend_sd_slot = 0;    // 1..20 = vakje schrijven, 0 = niets
int16_t plx_pend_sd_vals[5];
volatile bool plx_pend_usage0 = false;   // branduren-teller op 0
volatile long plx_pend_clock = 0;       // v1.18d: klok zetten: lokale tijd (s sinds 1970) van de browser, 0 = niets
volatile unsigned long plx_pend_clock_ms = 0;   // millis() bij ontvangst, om de verstreken tijd bij te tellen
uint8_t plx_pend_tries = 0;
char plx_last_cmd[48] = "";       // laatste opdracht + resultaat (voor /advanced)
// v1.18c: details (zelden veranderend): om het uur of op vraag, in plaats van de gewone minuutlezing
#define PLX_DET_MS  3600000UL
volatile bool plx_det_req = false;
unsigned long plx_det_at = 0;     // millis() van de laatste geslaagde detaillezing (0 = nog nooit)
unsigned long plx_det_try = 0;    // millis() van de laatste poging (een mislukte detaillezing pas na een uur opnieuw)
char plx_name[32] = "", plx_model[24] = "";
long plx_uptime = -1, plx_clock = -1;   // s sinds herstart; lokale tijd (s sinds 1970) bij plx_det_at
uint32_t plx_rb_count = 0;              // v1.24: getelde herstarts van de Proliphix (NVS plx_rb)
long plx_rb_last = 0, plx_rb_since = 0; // v1.24: laatste herstart / begin telling (lokale tijd, s sinds 1970; NVS plx_rbt / plx_rbs)
int  plx_fan = -1, plx_class = -1;
int  plx_sens[3]  = { -9999, -9999, -9999 };   // tiende °F; -9999 = niet aanwezig
int  plx_alarm[3] = { 0, 0, 0 };               // 1 groen, 2 geel, 3 rood; 0 = onbekend
long plx_usage = -1, plx_usage_reset = -1;     // branduren verwarming (min) en laatste reset (s sinds 1970)
int8_t  plx_dayclass[7] = { 0 };               // zo..za -> 1 In, 2 Out, 3 Away
int16_t plx_pstart[3][4], plx_pheat[3][4];     // [dagtype][periode]: start (min na middernacht), verwarming (tiende °F); -1 = onbekend
inline bool plxActive() { return feat_heat && heat_via == 0 && plx_ip[0] != 0; }
inline bool plxFresh()  { return plx_last_ok != 0 && millis() - plx_last_ok < PLX_STALE_MS; }

// v1.19: branduren-teller: seconden dat relais 1 (verwarming, niet bij Proliphix) OF relais 2 (SWW) aan staat.
// Bewaard in NVS (bu_sec) om het kwartier als hij veranderde, en vóór elke geplande herstart.
uint32_t burn_sec = 0, burn_saved = 0;
long burn_reset_t = 0;                   // lokale tijd (s sinds 1970) van de laatste reset; 0 = onbekend
unsigned long burn_last_ms = 0, burn_save_ms = 0;
volatile long burn_reset_req = -1;       // reset gevraagd door /burn_reset (waarde = tijd van de browser)
#define BURN_SAVE_MS (15UL * 60000UL)
void lampSave();   // v1.21: verderop
void burnSave() {
  lampSave();        // v1.21: verbruik lampen mee bewaren
  if (burn_sec == burn_saved) return;
  Preferences pb;                        // eigen handle: botst niet met een open "preferences"
  if (!pb.begin("sjalay-cfg", false)) return;
  pb.putUInt("bu_sec", burn_sec);
  pb.end();
  burn_saved = burn_sec;
}
void burnTick() {
  unsigned long now = millis();
  if (burn_last_ms == 0) { burn_last_ms = now; burn_save_ms = now; }
  if (burn_reset_req >= 0) {
    long t = burn_reset_req; burn_reset_req = -1;
    burn_sec = 0; burn_reset_t = t;
    Preferences pb;
    if (pb.begin("sjalay-cfg", false)) { pb.putUInt("bu_sec", 0); pb.putLong("bu_rst", burn_reset_t); pb.end(); }
    burn_saved = 0;
    Serial.println("[BURN] teller op 0");
  }
  unsigned long dt = now - burn_last_ms;
  if (dt >= 1000UL) {
    bool r1 = feat_heat && !plxActive() && heating_on;
    bool r2 = feat_sww && sww_on;
    if (r1 || r2) burn_sec += dt / 1000UL;
    burn_last_ms = now - (dt % 1000UL);
  }
  if (now - burn_save_ms >= BURN_SAVE_MS) { burn_save_ms = now; burnSave(); }   // v1.21: ook lampSave()
}
int sheets_last_code = 0;         // laatste HTTP-resultaatcode (0 = nog niet geprobeerd)
unsigned long sheets_last_post = 0;  // millis() van laatste poging
int sheets_interval_min = 5;      // instelbaar in Settings (1-60 min), default 5 — PIR-telvenster volgt deze waarde
inline unsigned long sheetsIntervalMs() { return (unsigned long)sheets_interval_min * 60000UL; }

// ============== POWERPIXELS ==============
#define MAX_PIXELS 30
Adafruit_NeoPixel pixels(1, PIXEL_PIN, NEO_GRB + NEO_KHZ800);  // lengte wordt in setup() aangepast

char pixel_nicknames[MAX_PIXELS][32];
int pixels_num = 8;                 // configureerbaar via Settings (1-30)
uint8_t neo_r = 255, neo_g = 255, neo_b = 255;
int pixel0_mode = 0;                // 0 = AUTO (PIR+LDR), 1 = MANUEEL
bool pixel0_manual_on = false;      // gewenste pixel 0-staat in MANUEEL-modus
bool pixel_on[MAX_PIXELS] = {false};
int light_on_min = 0;               // licht-aan tijd na PIR-trigger (0-30 min)
bool bed = false;                   // bed-modus: dwingt pixel 0 uit
int LDR_DARK_THRESHOLD = 60;   // v1.7: donker als light_ldr < drempel (0 = donker, 100 = fel)
unsigned long mov1_off_time = 0;
inline unsigned long lightOnDuration() { return (unsigned long)light_on_min * 60000UL + 5000UL; }

// ============== SHELLY-STOPCONTACTEN PER PIXEL (optioneel) ==============
// Elke pixel kan 0-3 Shelly-stopcontacten hebben die simultaan meeschakelen.
// Instelbaar in Settings als "ip:naam,ip:naam" per pixel; hier ontleed naar
// vaste arrays zodat er geen heap-fragmentatie ontstaat tijdens normaal gebruik.
#define MAX_SHELLY_PER_PIXEL 3
#define SHELLY_CFG_LEN 110
char shelly_cfg[MAX_PIXELS][SHELLY_CFG_LEN];                          // ruwe NVS-string, ook getoond in Settings
char shelly_ip[MAX_PIXELS][MAX_SHELLY_PER_PIXEL][16];
char shelly_nick[MAX_PIXELS][MAX_SHELLY_PER_PIXEL][24];
int shelly_count[MAX_PIXELS] = {0};
bool prev_pixel_on[MAX_PIXELS] = {false};   // voor rand-detectie: enkel sturen bij effectieve wissel

// v1.30: Edimax SP-2101W ("E" voor het IP): XML via POST op poort 10000, fabriekslogin (enkel lokaal netwerk).
// Automatisch uit per pixel (vanaf pixel 1), geldt voor elk stopcontact.
#define EDIMAX_USER "admin"
#define EDIMAX_PASS "1234"
#define PIXEL_OFF_MAX 720
bool sh_edimax[MAX_PIXELS][MAX_SHELLY_PER_PIXEL] = {{false}};
bool edi_off_retry[MAX_PIXELS][MAX_SHELLY_PER_PIXEL] = {{false}};   // UIT niet bevestigd -> bij de volgende uitlezing opnieuw
int pixel_off_min[MAX_PIXELS] = {0};                 // 0 = nooit
unsigned long pixel_on_ms[MAX_PIXELS] = {0};         // millis() waarop de pixel aanging (geldig als pixel_timing)
bool pixel_timing[MAX_PIXELS] = {false};

// v1.21: verbruik lampen via de Shelly's (per pixel max. MAX_SHELLY_PER_PIXEL)
float sh_w[MAX_PIXELS][MAX_SHELLY_PER_PIXEL];        // vermogen nu (W); NAN = onbekend
float sh_last_wh[MAX_PIXELS][MAX_SHELLY_PER_PIXEL];  // vorige stand van de Shelly-teller (Wh); <0 = nog geen
uint8_t sh_gen[MAX_PIXELS][MAX_SHELLY_PER_PIXEL];    // 0 onbekend, 2 = Gen2/Gen3 (/rpc), 1 = Gen1 (/meter/0)
unsigned long sh_ok_ms[MAX_PIXELS][MAX_SHELLY_PER_PIXEL];
float lamp_wh[MAX_PIXELS];                           // opgeteld verbruik per lamp (Wh), NVS-blob lw_px
float lamp_saved_sum = 0;
long  lamp_reset_t = 0;                              // lokale tijd (s sinds 1970) van de laatste reset
volatile long lamp_reset_req = -1;
int lamp_poll_idx = 0;                               // volgende Shelly (pixel * MAX_SHELLY_PER_PIXEL + slot)
unsigned long lamp_next_ms = 0, lamp_cycle_ms = 0;
#define LAMP_POLL_MS 60000UL                         // elke Shelly één keer per minuut
#define LAMP_FRESH_MS (3UL * 60000UL)

// Fade-engine (sin-ease, 1-10s, 20 stappen)
uint8_t currR[MAX_PIXELS], currG[MAX_PIXELS], currB[MAX_PIXELS];
uint8_t targetR[MAX_PIXELS], targetG[MAX_PIXELS], targetB[MAX_PIXELS];
uint8_t startR[MAX_PIXELS], startG[MAX_PIXELS], startB[MAX_PIXELS];
float fade_progress[MAX_PIXELS];
int fade_duration = 2;
const int FADE_NUM_STEPS = 20;
unsigned long fade_interval_ms = 100;
unsigned long lastFadeStep = 0;

// PIR-triggerbuffer (voor trig/X-min telling, venster = sheets_interval_min).
// Vergroot t.o.v. v0.16 (was 20) zodat ook bij een langer interval en frequente
// beweging de teller niet ondertelt doordat oudere triggers al verdrongen zijn.
#define MOV_BUF_SIZE 60
unsigned long mov1Times[MOV_BUF_SIZE] = {0};
int mov1_prev_state = HIGH;  // vorige PIR-staat, voor flankdetectie

Preferences preferences;
AsyncWebServer server(80);
DNSServer dnsServer;
const byte DNS_PORT = 53;

// ============== NVS KEYS ==============
const char* NVS_ROOM_ID    = "room_id";
const char* NVS_WIFI_SSID  = "wifi_ssid";
const char* NVS_WIFI_PASS  = "wifi_password";
const char* NVS_STATIC_IP  = "static_ip";

// ============== RUNTIME CONFIG (char[] i.p.v. String — BSS i.p.v. heap) ==============
char room_id[32]       = "Sjalay";
char wifi_ssid[64]     = "netwerknaam";
char wifi_pass[64]     = "paswoord";
char static_ip_str[20] = "192.168.xx.xx";
char mdns_name[32]     = "sjalay";  // -> http://sjalay.local/, instelbaar in Settings
char mac_address[20]   = "";

bool ap_mode_active = false;
bool static_ip_used = false;            // v1.14d: vast IP ingesteld (DNS dan zelf zetten)
IPAddress static_gw;                    // v1.14d: router = eerste DNS bij een vast IP
const IPAddress DNS_BACKUP(8, 8, 8, 8); // v1.14d: tweede DNS (Google) als reserve
unsigned long ap_idle_since = 0;   // v1.14b: laatste moment met een toestel op het setup-AP
#define AP_SSID       "Vakantiehuis-Setup"
#define AP_RETRY_MS   (5UL * 60UL * 1000UL)   // v1.14b: zonder bezoeker op het AP: na 5 min herstart (Wi-Fi opnieuw)
unsigned long boot_millis = 0;

// Crash-log episode-guard (voorkomt herhaalde logs binnen dezelfde lage-heap periode)
bool crash_logged_this_episode = false;

// ============== HELPER: gedeelde CSS (consistente look doorheen alle pagina's) ==============
void writeSharedCSS(AsyncResponseStream *p) {
  p->print(
    "<style>"
    "body{font-family:Arial,sans-serif;background:#fff;margin:0;padding:0;}"
    ".header{display:flex;background:#ffcc00;color:#000;padding:10px 15px;font-size:18px;font-weight:bold;align-items:center;}"
    ".header-left{flex:1;}.header-right{flex:1;text-align:right;font-size:15px;}"
    ".container{display:flex;min-height:calc(100vh - 44px);}"
    ".sidebar{width:80px;padding:10px 5px;background:#fff;border-right:3px solid #c00;box-sizing:border-box;flex-shrink:0;}"
    ".sidebar a{display:block;background:#369;color:#fff;padding:8px;margin:8px auto;text-decoration:none;font-weight:bold;font-size:12px;border-radius:6px;text-align:center;width:60px;}"
    ".sidebar a:hover{background:#036;}.sidebar a.active{background:#c00;}"
    ".main{flex:1;padding:15px;max-width:600px;overflow-y:auto;}"
    ".group-title{font-size:17px;font-style:italic;font-weight:bold;color:#369;margin:20px 0 8px 0;}"
    "table{width:100%;border-collapse:collapse;margin-bottom:15px;}"
    "td.label{color:#369;font-size:13px;padding:8px 5px;width:38%;border-bottom:1px solid #ddd;vertical-align:middle;}"
    "td.value{background:#e6f0ff;font-size:13px;padding:8px 5px;border-bottom:1px solid #ddd;text-align:center;vertical-align:middle;}"
    "td.control{font-size:13px;padding:8px 5px;border-bottom:1px solid #ddd;text-align:right;vertical-align:middle;}"
    ".slider{width:150px;height:28px;}"
    ".dot{display:inline-block;width:14px;height:14px;border-radius:50%;background:#bbb;vertical-align:middle;}"
    ".switch{position:relative;display:inline-block;width:50px;height:28px;vertical-align:middle;}"
    ".switch input{opacity:0;width:0;height:0;}"
    ".slider-switch{position:absolute;cursor:pointer;top:0;left:0;right:0;bottom:0;background:#ccc;transition:.4s;border-radius:28px;}"
    ".slider-switch:before{position:absolute;content:'';height:20px;width:20px;left:4px;bottom:4px;background:#fff;transition:.4s;border-radius:50%;}"
    "input:checked + .slider-switch{background:#369;}"
    "input:checked + .slider-switch:before{transform:translateX(22px);}"
    "input[type=text],input[type=password],input[type=number]{padding:5px;font-size:14px;}"
    "button,.btn{background:#369;color:#fff;border:none;padding:9px 18px;border-radius:6px;"
    "cursor:pointer;font-size:14px;text-decoration:none;display:inline-block;margin:4px 4px 4px 0;}"
    "button:hover,.btn:hover{background:#036;}"
    "button.danger,.btn.danger{background:#c00;}button.danger:hover,.btn.danger:hover{background:#900;}"
    "#status{color:#2a9d2a;font-weight:bold;margin-left:6px;}"
    "@media(max-width:600px){"
    ".container{flex-direction:column;}"
    ".sidebar{width:100%;border-right:none;border-bottom:3px solid #c00;padding:10px 0;display:flex;justify-content:center;box-sizing:border-box;}"
    ".sidebar a{width:70px;margin:0 4px;}"
    ".main{padding:10px;max-width:none;}"
    ".group-title{font-size:16px;margin:15px 0 6px 0;}"
    "td.label{font-size:12px;padding:6px 4px;width:40%;}"
    "td.value{font-size:12px;padding:6px 4px;}"
    "td.control{padding:6px 4px;}"
    ".slider{width:100%;max-width:150px;}"
    "}"
    "</style>"
  );
}

void writeSidebar(AsyncResponseStream *p, const char* active) {
  p->print("<div class=\"sidebar\">");
  p->print("<a href=\"/\" style=\"font-size:20px;padding:6px;\" title=\"Eenvoudige weergave\">&#127968;</a>");
  p->printf("<a href=\"/advanced\" class=\"%s\">Status</a>", strcmp(active,"status")==0 ? "active":"");
  p->printf("<a href=\"/update\" class=\"%s\">OTA</a>", strcmp(active,"ota")==0 ? "active":"");
  p->print("<a href=\"/json\">JSON</a>");
  p->printf("<a href=\"/settings\" class=\"%s\">Settings</a>", strcmp(active,"settings")==0 ? "active":"");
  p->print("</div>");
}

void writeHeader(AsyncResponseStream *p) {
  unsigned long upt = (millis() - boot_millis) / 1000;
  p->print("<div class=\"header\"><div class=\"header-left\">");
  p->print(room_id);
  p->print("<span style=\"font-size:12px;font-weight:normal;opacity:.75\"> &middot; Vakantiehuis v" VH_VERSION "</span>");   // v1.13
  p->print("</div><div class=\"header-right\" id=\"hdr-clock\">");
  p->printf("uptime %luu %02lum", upt/3600, (upt%3600)/60);
  p->print(" <span id=\"status\"></span></div></div>");
}

// ============== SENSOR HELPERS ==============
float calculateDewPoint(float t, float h) {
  return isnan(t) || isnan(h) ? 0 : t - ((100 - h) / 5.0);
}

int scaleLDR(int r) { return map(constrain(r, 100, 3800), 100, 3800, 0, 100); }   // v1.7: 0 = donker, 100 = fel

void pushEvent(unsigned long *buf, int size) {
  for (int i = size - 1; i > 0; i--) buf[i] = buf[i - 1];
  buf[0] = millis();
}

int countRecent(unsigned long *buf, int size, unsigned long windowMs) {
  int c = 0;
  unsigned long now = millis();
  for (int i = 0; i < size; i++) if (buf[i] > 0 && now - buf[i] < windowMs) c++;
  return c;
}

// ============== DS18B20 MULTI-SENSOR ==============
// v1.23: herscan op adres. Een sensor die al bekend was, houdt zijn nummer (en dus zijn naam en rollen);
// nieuwe sensoren komen achteraan met een standaardnaam; een bekende sensor die nu niet antwoordt, blijft staan
// (status "geen antwoord", knop vergeten in /settings). Vroeger werd alles hernummerd in de volgorde van de bus,
// waardoor namen en rollen bij een andere sensor terechtkwamen (Sjalay 11/12).
void scanDS18B20() {
  Serial.println("DS18B20: scanning 1-Wire bus...");
  OneWireNg::Id found[DS_MAX_SENSORS + 4];
  int nfound = 0;
  OneWireNg::Id id;
  ow.searchReset();
  while (nfound < DS_MAX_SENSORS + 4) {
    if (ow.search(id) != OneWireNg::EC_SUCCESS) break;
    if (id[0] != 0x28) continue;
    memcpy(found[nfound], id, 8);
    Serial.printf("  Gevonden: ");
    for (int j = 0; j < 8; j++) Serial.printf("%02X", id[j]);
    Serial.println();
    nfound++;
  }

  preferences.begin("sjalay-cfg", false);
  int old = constrain(preferences.getInt("ds_count", 0), 0, DS_MAX_SENSORS);
  bool seen[DS_MAX_SENSORS + 4] = {false};
  ds_count = 0;
  // 1. bekende sensoren behouden hun nummer
  for (int i = 0; i < old; i++) {
    char akey[16]; snprintf(akey, sizeof(akey), "ds_addr_%d", i);
    if (preferences.getBytesLength(akey) != 8) break;     // reeks onderbroken: rest als nieuw behandelen
    preferences.getBytes(akey, ds_addrs[i], 8);
    bool present = false;
    for (int f = 0; f < nfound; f++) if (!seen[f] && memcmp(found[f], ds_addrs[i], 8) == 0) { seen[f] = true; present = true; break; }
    char nkey[16]; snprintf(nkey, sizeof(nkey), "ds_nick_%d", i);
    char defnick[48]; snprintf(defnick, sizeof(defnick), "%s DS %d", room_id, i + 1);
    String nick = preferences.getString(nkey, defnick);
    strlcpy(ds_nicknames[i], nick.c_str(), sizeof(ds_nicknames[i]));
    temp_ds_arr[i] = 0.0f;
    ds_fail_streak[i] = present ? 0 : DS_FAIL_THRESHOLD;   // ontbreekt: meteen "geen antwoord"
    if (!present) Serial.printf("  Sensor %d (%s) niet gevonden: blijft staan\n", i + 1, ds_nicknames[i]);
    ds_count++;
  }
  // 2. nieuwe sensoren achteraan, met standaardnaam
  for (int f = 0; f < nfound && ds_count < DS_MAX_SENSORS; f++) {
    if (seen[f]) continue;
    int i = ds_count;
    memcpy(ds_addrs[i], found[f], 8);
    char akey[16]; snprintf(akey, sizeof(akey), "ds_addr_%d", i);
    preferences.putBytes(akey, ds_addrs[i], 8);
    char nkey[16]; snprintf(nkey, sizeof(nkey), "ds_nick_%d", i);
    char defnick[48]; snprintf(defnick, sizeof(defnick), "%s DS %d", room_id, i + 1);
    preferences.putString(nkey, defnick);                 // nooit de naam van een vroegere sensor overnemen
    strlcpy(ds_nicknames[i], defnick, sizeof(ds_nicknames[i]));
    temp_ds_arr[i] = 0.0f;
    ds_fail_streak[i] = 0;
    Serial.printf("  Nieuwe sensor -> nummer %d\n", i + 1);
    ds_count++;
  }
  Serial.printf("DS18B20: %d op de bus, %d geregistreerd\n", nfound, ds_count);
  if (nfound == 0) Serial.println("DS18B20: geen sensoren op de bus (RoomSense niet aangesloten?)");
  preferences.putInt("ds_count", ds_count);
  ds_primary = constrain(preferences.getInt("ds_primary", 0), 0, max(ds_count - 1, 0));
  preferences.putInt("ds_primary", ds_primary);
  ds_boiler = preferences.getInt("ds_boiler", -1);  if (ds_boiler >= ds_count) ds_boiler = -1;
  preferences.putInt("ds_boiler", ds_boiler);
  ds_cellar = preferences.getInt("ds_cellar", -1);  if (ds_cellar >= ds_count) ds_cellar = -1;
  preferences.putInt("ds_cellar", ds_cellar);
  ds_pump = preferences.getInt("ds_pump", -1);      if (ds_pump >= ds_count) ds_pump = -1;
  preferences.putInt("ds_pump", ds_pump);
  ds_return = preferences.getInt("ds_return", -1);  if (ds_return >= ds_count) ds_return = -1;
  preferences.putInt("ds_return", ds_return);
  preferences.end();
}

// v1.23: één sensor vergeten (enkel als hij niet antwoordt en geen kamersensor is). De nummers erboven schuiven
// één plaats op, samen met hun naam, adres en rollen.
bool dsForget(int n) {
  if (n < 0 || n >= ds_count || n == ds_primary) return false;
  preferences.begin("sjalay-cfg", false);
  for (int i = n; i < ds_count - 1; i++) {
    memcpy(ds_addrs[i], ds_addrs[i + 1], 8);
    strlcpy(ds_nicknames[i], ds_nicknames[i + 1], sizeof(ds_nicknames[i]));
    temp_ds_arr[i] = temp_ds_arr[i + 1];
    ds_fail_streak[i] = ds_fail_streak[i + 1];
    char akey[16]; snprintf(akey, sizeof(akey), "ds_addr_%d", i);
    char nkey[16]; snprintf(nkey, sizeof(nkey), "ds_nick_%d", i);
    preferences.putBytes(akey, ds_addrs[i], 8);
    preferences.putString(nkey, ds_nicknames[i]);
  }
  ds_count--;
  char akey[16]; snprintf(akey, sizeof(akey), "ds_addr_%d", ds_count);
  char nkey[16]; snprintf(nkey, sizeof(nkey), "ds_nick_%d", ds_count);
  preferences.remove(akey);
  preferences.remove(nkey);
  int *roles[5] = {&ds_primary, &ds_boiler, &ds_cellar, &ds_pump, &ds_return};
  for (int r = 0; r < 5; r++) {
    if (*roles[r] == n) *roles[r] = -1;
    else if (*roles[r] > n) (*roles[r])--;
  }
  if (ds_primary < 0) ds_primary = 0;
  preferences.putInt("ds_count", ds_count);
  preferences.putInt("ds_primary", ds_primary);
  preferences.putInt("ds_boiler", ds_boiler);
  preferences.putInt("ds_cellar", ds_cellar);
  preferences.putInt("ds_pump", ds_pump);
  preferences.putInt("ds_return", ds_return);
  preferences.end();
  return true;
}

void loadDS18B20fromNVS() {
  preferences.begin("sjalay-cfg", true);
  ds_count = preferences.getInt("ds_count", 0);
  ds_primary = constrain(preferences.getInt("ds_primary", 0), 0, max(ds_count - 1, 0));
  ds_boiler = preferences.getInt("ds_boiler", -1);
  if (ds_boiler >= ds_count) ds_boiler = -1;
  ds_cellar = preferences.getInt("ds_cellar", -1);
  if (ds_cellar >= ds_count) ds_cellar = -1;
  ds_pump = preferences.getInt("ds_pump", -1);
  if (ds_pump >= ds_count) ds_pump = -1;
  ds_return = preferences.getInt("ds_return", -1);
  if (ds_return >= ds_count) ds_return = -1;
  for (int i = 0; i < ds_count; i++) {
    char akey[16]; snprintf(akey, sizeof(akey), "ds_addr_%d", i);
    preferences.getBytes(akey, ds_addrs[i], 8);
    char nkey[16]; snprintf(nkey, sizeof(nkey), "ds_nick_%d", i);
    char defnick[48]; snprintf(defnick, sizeof(defnick), "%s DS %d", room_id, i + 1);
    String tmp = preferences.getString(nkey, defnick);
    strlcpy(ds_nicknames[i], tmp.c_str(), sizeof(ds_nicknames[i]));
    temp_ds_arr[i] = 0.0;
  }
  preferences.end();
}

void readDS18B20temps() {
  if (ds_count == 0) return;
  // v1.6: rail zonder voeding of opwarmend -> niet lezen, laatste waarden en tellers blijven staan
  if (dhtpc_state == PC_OFF || dhtpc_state == PC_WARMUP) return;
  bool discard85 = ds_after_pc;
  ds_after_pc = false;
  ow.reset();
  ow.writeByte(0xCC);  // SKIP ROM - alle sensoren tegelijk
  ow.writeByte(0x44);  // CONVERT T
  delay(750);

  for (int i = 0; i < ds_count; i++) {
    ds_valid_this_read[i] = false;
    ow.reset();
    ow.writeByte(0x55);  // MATCH ROM
    for (int j = 0; j < 8; j++) ow.writeByte(ds_addrs[i][j]);
    ow.writeByte(0xBE);  // READ SCRATCHPAD

    uint8_t data[9];
    for (int j = 0; j < 9; j++) data[j] = ow.touchByte(0xFF);

    bool allFF = true;                    // v1.23: niemand antwoordt -> alles 0xFF (zou als -0,06 °C kunnen lukken)
    for (int j = 0; j < 9; j++) if (data[j] != 0xFF) { allFF = false; break; }
    uint8_t crc = OneWireNg::crc8(data, 8);
    if (allFF || crc != data[8]) {
      Serial.printf("[DS18B20] %s sensor %d — waarde genegeerd\n", allFF ? "geen antwoord" : "CRC fout", i);
      if (ds_fail_streak[i] < 255) ds_fail_streak[i]++;
      ds_fail_total++;
      continue;
    }
    int16_t raw = (int16_t)((data[1] << 8) | data[0]);
    float t = raw / 16.0f;
    if (discard85 && raw == 0x0550) {   // v1.6: power-on-waarde 85,0 °C na power cycle: negeren, geen fout tellen
      Serial.printf("[DS18B20] sensor %d: 85,0 °C power-on-waarde genegeerd\n", i);
      continue;
    }
    if (t >= -55.0f && t <= 125.0f) {
      temp_ds_arr[i] = t;
      ds_valid_this_read[i] = true;
      ds_fail_streak[i] = 0;
    } else {
      if (ds_fail_streak[i] < 255) ds_fail_streak[i]++;
      ds_fail_total++;
    }
  }
  temp_ds     = (ds_primary >= 0 && ds_primary < ds_count) ? temp_ds_arr[ds_primary] : 0.0f;
  temp_boiler = (ds_boiler  >= 0 && ds_boiler  < ds_count) ? temp_ds_arr[ds_boiler]  : 0.0f;
}

// ============== v1.5 DHT22 POWER CYCLE (relais 3, IO19) ==============
void dhtpcStart(const char* why) {
  dhtpc_state = PC_OFF;
  dhtpc_t = millis();
  dhtpc_ever = true;
  dhtpc_total++;
  setStage(STG_DHTPW);
  pinMode(DHT_PIN, OUTPUT);
  digitalWrite(DHT_PIN, LOW);   // datapin laag: anders houdt de pull-up de sensor via zijn beschermdiode half gevoed
  setRelay3(true);              // DHT22 zonder voeding
  Serial.printf("[DHT22] power cycle #%u gestart (%s), %u fouten op rij\n", (unsigned)dhtpc_total, why, (unsigned)dht_fail_streak);
}

void updateDhtPowerCycle() {
  unsigned long now = millis();
  switch (dhtpc_state) {
    case PC_IDLE:
      if (dhtpc_manual) {
        dhtpc_manual = false;
        dhtpcStart("handmatig");
      } else if (!dht_ok && dht_fail_streak >= DHT_PC_TRIGGER_FAILS) {
        unsigned long wait_ms = (dhtpc_attempts >= DHT_PC_FAST_ATTEMPTS) ? DHT_PC_SLOW_RETRY_MS : DHT_PC_FAST_RETRY_MS;
        if (!dhtpc_ever || (now - dhtpc_last_end) >= wait_ms) dhtpcStart("auto");
      }
      break;
    case PC_OFF:
      if (now - dhtpc_t >= DHT_PC_OFF_MS) {
        setRelay3(false);                 // sensorrail weer gevoed
        ds_after_pc = true;               // v1.6
        pinMode(DHT_PIN, INPUT_PULLUP);   // v1.10: dht.begin() weg
        dhtpc_state = PC_WARMUP;
        dhtpc_t = now;
      }
      break;
    case PC_WARMUP:
      if (now - dhtpc_t >= DHT_PC_WARMUP_MS) {
        dhtpc_state = PC_CHECK;
        dhtpc_check_fails = 0;
        dhtpc_t = now;
      }
      break;
    case PC_CHECK:
      if (now - dhtpc_t >= DHT_PC_CHECK_MAX_MS) {   // veiligheidsnet
        if (dhtpc_attempts < 255) dhtpc_attempts++;
        dhtpc_state = PC_IDLE;
        dhtpc_last_end = now;
      }
      break;
  }
}

// Na elke DHT-lezing aanroepen: beoordeelt de controlefase van een power cycle
void dhtpcEvaluate() {
  if (dhtpc_state != PC_CHECK) return;
  unsigned long now = millis();
  if (dht_ok) {
    Serial.println("[DHT22] power cycle geslaagd: sensor leest weer");
    dhtpc_attempts = 0;
    dhtpc_state = PC_IDLE;
    dhtpc_last_end = now;
  } else if (++dhtpc_check_fails >= DHT_PC_CHECK_READS) {
    if (dhtpc_attempts < 255) dhtpc_attempts++;
    Serial.printf("[DHT22] power cycle mislukt (poging %u op rij)\n", (unsigned)dhtpc_attempts);
    dhtpc_state = PC_IDLE;
    dhtpc_last_end = now;
  }
}

// v1.10: eigen DHT22-uitlezing (overgenomen uit ROOM v3.4.4, zie changelog)
// Wacht zolang de lijn op 'level' staat, max. max_us. Geeft de duur in µs terug, of -1 bij time-out.
static inline int32_t dhtWait(int level, uint32_t max_us, uint32_t cyc_per_us) {
  uint32_t start = esp_cpu_get_cycle_count();
  uint32_t limit = max_us * cyc_per_us;
  while (gpio_get_level((gpio_num_t)DHT_PIN) == level) {
    if (esp_cpu_get_cycle_count() - start > limit) return -1;
  }
  return (int32_t)((esp_cpu_get_cycle_count() - start) / cyc_per_us);
}

// Lees de DHT22: true + t (°C) en h (%) bij een geldige meting, anders false en NaN.
bool dhtRead22(float &t, float &h) {
  t = NAN; h = NAN;
  uint8_t d[5] = {0, 0, 0, 0, 0};
  uint32_t cpu = getCpuFrequencyMhz();
  // Startsignaal: 1,1 ms laag (DHT22 vraagt >= 1 ms), dan loslaten (pull-up)
  pinMode(DHT_PIN, OUTPUT);
  digitalWrite(DHT_PIN, LOW);
  delayMicroseconds(1100);
  pinMode(DHT_PIN, INPUT_PULLUP);
  bool ok = true;
  noInterrupts();                                    // tijdkritisch: hooguit ±5 ms
  if (dhtWait(1, 200, cpu) < 0) ok = false;          // sensor trekt laag na 20-40 µs
  if (ok && dhtWait(0, 100, cpu) < 0) ok = false;    // antwoord laag ±80 µs
  if (ok && dhtWait(1, 100, cpu) < 0) ok = false;    // antwoord hoog ±80 µs
  for (int i = 0; ok && i < 40; i++) {
    if (dhtWait(0, 100, cpu) < 0) { ok = false; break; }       // ±50 µs laag
    int32_t hi = dhtWait(1, 100, cpu);                          // 26-28 µs = 0, ±70 µs = 1
    if (hi < 0) { ok = false; break; }
    d[i / 8] <<= 1;
    if (hi > 40) d[i / 8] |= 1;
  }
  interrupts();
  if (!ok || (uint8_t)(d[0] + d[1] + d[2] + d[3]) != d[4]) return false;
  h = ((d[0] << 8) | d[1]) * 0.1f;
  float tt = (((d[2] & 0x7F) << 8) | d[3]) * 0.1f;
  t = (d[2] & 0x80) ? -tt : tt;
  return true;
}

// v1.10: NVS-bezetting per naamruimte (enkel tonen, uit ROOM v3.4.5)
bool nvsKnownNamespace(const char* ns) {   // van deze sketch of van het systeem
  return !strcmp(ns, "sjalay-cfg") || !strcmp(ns, "crash-log") || !strcmp(ns, "diag") ||
         !strncmp(ns, "nvs.", 4) || !strcmp(ns, "phy") || !strcmp(ns, "misc");
}
int nvsListNamespaces(NvsNs* out, int max) {
  int n = 0;
  nvs_iterator_t it = NULL;
  esp_err_t res = nvs_entry_find(NVS_DEFAULT_PART_NAME, NULL, NVS_TYPE_ANY, &it);
  while (res == ESP_OK) {
    nvs_entry_info_t info;
    nvs_entry_info(it, &info);
    bool seen = false;
    for (int i = 0; i < n; i++) if (!strcmp(out[i].name, info.namespace_name)) { seen = true; break; }
    if (!seen && n < max) { strlcpy(out[n].name, info.namespace_name, sizeof(out[n].name)); out[n].used = 0; n++; }
    res = nvs_entry_next(&it);
  }
  nvs_release_iterator(it);
  for (int i = 0; i < n; i++) {
    nvs_handle_t h;
    if (nvs_open(out[i].name, NVS_READONLY, &h) == ESP_OK) { nvs_get_used_entry_count(h, &out[i].used); nvs_close(h); }
  }
  return n;
}

void readAllSensors() {
  // v1.4: DHT22 met bewaking. Bij een mislukte lezing blijven humi/temp_dht op de
  // laatste geldige waarde staan (vocht/dauwpunt), tot de sensor terugkeert.
  setStage(STG_DHT);
  bool dht_skip = (dhtpc_state == PC_OFF || dhtpc_state == PC_WARMUP);  // v1.5: sensor zonder voeding of opwarmend -> niet lezen
  float h_new = NAN, t_new = NAN;
  if (!dht_skip) {
    dhtRead22(t_new, h_new);   // v1.10: eigen uitlezing, interrupts hooguit ±5 ms uit; fout -> NaN
  }
  if (dht_skip) {
    // geen lezing, tellers ongemoeid laten
  } else if (!isnan(h_new) && !isnan(t_new)) {
    humi = h_new;
    temp_dht = t_new;
    dht_ok = true;
    dht_ever_valid = true;
    dht_fail_streak = 0;
    dht_last_valid_ms = millis();
  } else {
    dht_ok = false;
    dht_fail_streak++;   // v1.10: 32-bit
    dht_fail_total++;
    if (dht_fail_streak % DHT_REINIT_AFTER == 0) {
      pinMode(DHT_PIN, INPUT_PULLUP);   // v1.10: was dht.begin()
      dht_reinit_count++;
      Serial.printf("[DHT22] %u fouten op rij -> pin opnieuw ingesteld (#%u)\n", (unsigned)dht_fail_streak, (unsigned)dht_reinit_count);
    }
  }
  if (!dht_skip) dhtpcEvaluate();
  dew = calculateDewPoint(temp_dht, humi);  // 0 zolang er nog nooit een geldige meting was
  dew_valid = dht_ever_valid && !isnan(humi) && (millis() - dht_last_valid_ms < DEW_STALE_MS);   // v1.24
  setStage(STG_DS);
  readDS18B20temps();
  if (dhtpc_state != PC_OFF && dhtpc_state != PC_WARMUP) light_ldr = scaleLDR(analogRead(LDR_ANALOG));   // v1.6: rail uit -> LDR vasthouden

  // --- Kamertemperatuur: primaire DS18B20 -> terugval DHT22 -> anders onbetrouwbaar ---
  bool primary_missing = (ds_count == 0) || (ds_primary < 0) || (ds_primary >= ds_count)
                          || (ds_fail_streak[ds_primary] >= DS_FAIL_THRESHOLD)
                          || (temp_ds < SENSOR_TEMP_MIN) || (temp_ds > SENSOR_TEMP_MAX);
  room_temp = temp_ds;
  temp_melding[0] = '\0';
  room_source[0] = '\0';
  room_temp_reliable = true;
  room_temp_fallback = primary_missing;
  if (primary_missing) {
    room_temp = temp_dht;
    strncpy(room_source, "DHT22 (fallback)", sizeof(room_source) - 1);
    strncpy(temp_melding, ds_count == 0 ? "Geen DS18B20 gevonden - DHT22 actief (fallback)" : "DS18B20 (kamer) defect - DHT22 actief (fallback)", sizeof(temp_melding) - 1);
    bool dht_fresh = dht_ever_valid && (millis() - dht_last_valid_ms < DHT_FALLBACK_MAX_AGE_MS);
    if (!dht_fresh || isnan(temp_dht) || temp_dht < SENSOR_TEMP_MIN || temp_dht > SENSOR_TEMP_MAX) {
      room_temp = 0.0;
      room_temp_reliable = false;
      strncpy(room_source, "geen betrouwbare sensor", sizeof(room_source) - 1);
      strncpy(temp_melding, "Beide temp-sensoren defect - verwarming geblokkeerd!", sizeof(temp_melding) - 1);
    }
  } else {
    strncpy(room_source, ds_nicknames[ds_primary], sizeof(room_source) - 1);
    strncpy(temp_melding, "DS18B20 (kamer) actief", sizeof(temp_melding) - 1);
  }

  // --- Boilertemperatuur: enkel de toegewezen DS-sensor, GEEN terugval mogelijk ---
  boiler_melding[0] = '\0';
  boiler_temp_reliable = true;
  bool boiler_missing = (ds_boiler < 0) || (ds_boiler >= ds_count)
                         || (ds_fail_streak[ds_boiler] >= DS_FAIL_THRESHOLD)
                         || (temp_boiler < SENSOR_BOILER_MIN) || (temp_boiler > SENSOR_BOILER_MAX);
  if (boiler_missing) {
    boiler_temp_reliable = false;
    strncpy(boiler_melding, ds_boiler < 0 ? "Geen boilersensor toegewezen - SWW-pomp geblokkeerd" : "Boilersensor defect/ontbreekt - SWW-pomp geblokkeerd", sizeof(boiler_melding) - 1);
  }

  mov1_triggers = countRecent(mov1Times, MOV_BUF_SIZE, sheetsIntervalMs());
}

// ============== VERWARMINGSLOGICA + RELAIS 1 (WOLF E1) ==============
// Automatisch: softwarethermostaat met dauwpuntbeveiliging (effective = max(setpoint, dew+margin))
//              en een ECHTE symmetrische hysteresisband rond de effectieve setpoint
//              (AAN onder setpoint-hyst/2, UIT boven setpoint+hyst/2, ertussen: stand behouden).
//              V0.10 en vroeger gebruikte enkel een vaste -0.5°C-offset zonder aparte
//              uitschakeldrempel -> geen echte band -> pendelde bij grensgevallen.
// Handmatig:   relais volgt rechtstreeks de UI-schakelaar (voor test zonder werkende sensoren)
// Veiligheid (ALTIJD actief, ongeacht modus):
//   1) geforceerd UIT zodra room_temp de bovengrens van de setpoint-slider bereikt
//   2) geforceerd UIT bij onbetrouwbare temperatuurdata (room_temp_reliable == false)
void updateHeatingLogic() {
  // v1.18: met Proliphix regelt die zelf; relais 1 blijft in rust, heating_on = "Proliphix verwarmt"
  // (zo blijven duty-cyclus, /json en de Sheet-kolom HEAT kloppen).
  if (plxActive()) {
    setRelay(false);
    bool on = plxFresh() && plx_hvac >= 3 && plx_hvac <= 5;
    if (plxFresh() && !isnan(plx_sp)) effective_setpoint = plx_sp;
    if (on != heating_on) {
      heating_on = on;
      Serial.printf("[PLX] verwarmt -> %s\n", heating_on ? "JA" : "NEE");
    }
    return;
  }
  bool new_state;
  if (heating_auto) {
    // v1.24: zonder recent dauwpunt (DHT22 stil > 15 min) geen dauwpuntcorrectie met een oude waarde
    effective_setpoint = (dew_enabled && dew_valid) ? max((float)heating_setpoint, dew + dew_margin) : (float)heating_setpoint;
    float half = hyst_cv / 2.0f;
    if (room_temp < effective_setpoint - half) new_state = true;
    else if (room_temp > effective_setpoint + half) new_state = false;
    else new_state = heating_on;  // binnen de band: huidige stand behouden (dit IS de hysterese)
  } else {
    effective_setpoint = heating_setpoint;
    new_state = relay_manual;
  }

  if (room_temp >= HEATING_SETPOINT_MAX) new_state = false;  // veiligheidsgrens
  if (!room_temp_reliable) new_state = false;                // geen betrouwbare data
  if (!feat_heat) new_state = false;                         // v1.12: geen verwarming in dit huis

  if (new_state != heating_on) {
    heating_on = new_state;
    setRelay(heating_on);
    Serial.printf("[RELAIS1] -> %s (modus: %s)\n", heating_on ? "AAN" : "UIT", heating_auto ? "automatisch" : "handmatig");
  }
}

// ============== SWW-LOGICA + RELAIS 2 (LAADPOMP) ==============
// Zelfde opzet als de verwarming: Automatisch (hysteresisband rond boiler_setpoint) of
// Handmatig, met dezelfde twee veiligheidslagen, ALTIJD actief ongeacht modus.
void updateSWWLogic() {
  bool new_state;
  if (sww_auto) {
    float half = hyst_sww / 2.0f;
    if (temp_boiler < boiler_setpoint - half) new_state = true;
    else if (temp_boiler > boiler_setpoint + half) new_state = false;
    else new_state = sww_on;
  } else {
    new_state = relay2_manual;
  }

  if (temp_boiler >= BOILER_SETPOINT_MAX) new_state = false;  // veiligheidsgrens
  if (!boiler_temp_reliable) new_state = false;                // geen bruikbare boilersensor
  if (!feat_sww) new_state = false;                            // v1.12: geen SWW-boiler in dit huis

  if (new_state != sww_on) {
    sww_on = new_state;
    setRelay2(sww_on);
    Serial.printf("[RELAIS2] -> %s (modus: %s)\n", sww_on ? "AAN" : "UIT", sww_auto ? "automatisch" : "handmatig");
  }
}

// Duty-cyclus: elke loop-cyclus tijd bijhouden, elke 20 min een sample wegschrijven.
// duty% = gemiddelde "aan"-fractie over de laatste (max 12) samples = laatste 4 uur.
void updateDutyCycle() {
  unsigned long now = millis();
  if (duty_last_tick == 0) { duty_last_tick = now; duty_window_start = now; }
  unsigned long dt = now - duty_last_tick;
  duty_last_tick = now;
  if (heating_on) duty_on_accum_ms += dt;

  if (now - duty_window_start >= DUTY_WINDOW_MS) {
    float frac = (float)duty_on_accum_ms / (float)DUTY_WINDOW_MS;
    if (frac > 1.0f) frac = 1.0f;
    duty_slots[duty_slot_idx] = frac;
    duty_slot_idx = (duty_slot_idx + 1) % DUTY_SLOTS;
    if (duty_slot_count < DUTY_SLOTS) duty_slot_count++;
    duty_on_accum_ms = 0;
    duty_window_start = now;
  }
}

float getDutyPercent() {
  if (duty_slot_count == 0) return 0.0f;
  float sum = 0;
  for (int i = 0; i < duty_slot_count; i++) sum += duty_slots[i];
  return (sum / duty_slot_count) * 100.0f;
}

// ============== FADE-ENGINE (sin-ease, identiek aan ROOM-sketch) ==============
void initFadeEngine() {
  for (int i = 0; i < pixels_num; i++) {
    uint32_t c = pixels.getPixelColor(i);
    currR[i] = (c >> 16) & 0xFF;
    currG[i] = (c >> 8) & 0xFF;
    currB[i] = c & 0xFF;
    targetR[i] = currR[i]; targetG[i] = currG[i]; targetB[i] = currB[i];
    startR[i] = currR[i]; startG[i] = currG[i]; startB[i] = currB[i];
    fade_progress[i] = 1.0f;
  }
}

void setTargetColor(int idx, uint8_t r, uint8_t g, uint8_t b) {
  if (idx < 0 || idx >= pixels_num) return;
  if (targetR[idx] != r || targetG[idx] != g || targetB[idx] != b) {
    targetR[idx] = r; targetG[idx] = g; targetB[idx] = b;
    startR[idx] = currR[idx]; startG[idx] = currG[idx]; startB[idx] = currB[idx];
    fade_progress[idx] = 0.0f;
  }
}

void updateFades() {
  unsigned long now = millis();
  if (now - lastFadeStep < fade_interval_ms) return;
  lastFadeStep = now;
  bool changed = false;

  for (int i = 0; i < pixels_num; i++) {
    if (fade_progress[i] >= 1.0f && currR[i] == targetR[i] && currG[i] == targetG[i] && currB[i] == targetB[i]) continue;

    fade_progress[i] += 1.0f / FADE_NUM_STEPS;
    if (fade_progress[i] > 1.0f) fade_progress[i] = 1.0f;
    float ease = sin(fade_progress[i] * PI / 2.0f);

    currR[i] = constrain(startR[i] + (int)round((targetR[i] - startR[i]) * ease), 0, 255);
    currG[i] = constrain(startG[i] + (int)round((targetG[i] - startG[i]) * ease), 0, 255);
    currB[i] = constrain(startB[i] + (int)round((targetB[i] - startB[i]) * ease), 0, 255);

    if (fade_progress[i] >= 1.0f) { currR[i] = targetR[i]; currG[i] = targetG[i]; currB[i] = targetB[i]; }

    pixels.setPixelColor(i, currR[i], currG[i], currB[i]);
    changed = true;
  }
  if (changed) pixels.show();
}

void updateFadeInterval() {
  fade_duration = constrain(fade_duration, 1, 10);
  fade_interval_ms = (fade_duration * 1000UL) / FADE_NUM_STEPS;
  if (fade_interval_ms < 10) fade_interval_ms = 10;
}

// ============== PIXEL-AANSTURING (elke loop-cyclus) ==============
// Pixel 0: AUTO (PIR MOV1 + donker via LDR) of MANUEEL AAN. Bed-modus dwingt pixel 0 uit.
// Pixel 1+: rechtstreeks manueel aan/uit (pixel_on[]), geen bed-override (enkel de MOV-pixel).
void updatePixelLogic() {
  for (int i = 0; i < pixels_num; i++) {
    if (i == 0) {
      if (bed) {
        setTargetColor(0, 0, 0, 0);
        pixel_on[0] = false;
      } else if (pixel0_mode == 1) {
        bool on = pixel0_manual_on;
        setTargetColor(0, on ? neo_r : 0, on ? neo_g : 0, on ? neo_b : 0);
        pixel_on[0] = on;
      } else {
        bool dark = (light_ldr < LDR_DARK_THRESHOLD);
        bool movement = (millis() < mov1_off_time);
        bool on = dark && movement;
        setTargetColor(0, on ? neo_r : 0, on ? neo_g : 0, on ? neo_b : 0);
        pixel_on[0] = on;
      }
      continue;
    }
    // Normale pixels: rechtstreeks manueel
    if (pixel_on[i]) setTargetColor(i, neo_r, neo_g, neo_b);
    else setTargetColor(i, 0, 0, 0);
  }
}

// ============== SHELLY-KOPPELING: ontleden + versturen ==============
// Ontleedt shelly_cfg[idx] ("ip:naam,ip:naam,...") naar shelly_ip[]/shelly_nick[].
// Gebeurt enkel bij boot en na het opslaan van Settings — niet in de hete lus.
void parseShellyConfig(int idx) {
  shelly_count[idx] = 0;
  if (idx < 0 || idx >= MAX_PIXELS) return;
  char buf[SHELLY_CFG_LEN];
  strlcpy(buf, shelly_cfg[idx], sizeof(buf));
  char *saveptr;
  char *entry = strtok_r(buf, ",", &saveptr);
  while (entry != NULL && shelly_count[idx] < MAX_SHELLY_PER_PIXEL) {
    while (*entry == ' ') entry++;  // spaties na komma negeren
    char *colon = strchr(entry, ':');
    bool edi = (*entry == 'E' || *entry == 'e');   // v1.30
    if (edi) entry++;
    if (colon != NULL && colon > entry) {
      *colon = '\0';
      sh_edimax[idx][shelly_count[idx]] = edi;
      edi_off_retry[idx][shelly_count[idx]] = false;
      strlcpy(shelly_ip[idx][shelly_count[idx]], entry, sizeof(shelly_ip[idx][0]));
      strlcpy(shelly_nick[idx][shelly_count[idx]], colon + 1, sizeof(shelly_nick[idx][0]));
      shelly_count[idx]++;
    }
    entry = strtok_r(NULL, ",", &saveptr);
  }
}

void parseAllShellyConfig() {
  for (int i = 0; i < MAX_PIXELS; i++) parseShellyConfig(i);
}

// Simpele lokale HTTP-GET naar de Shelly relay-API (werkt op Gen1 én Gen2/3).
// Korte timeouts zodat een uitgeschakelde/onbereikbare Shelly de loop() niet lang blokkeert.
void sendShellyCommand(const char* ip, bool on) {
  if (strlen(ip) == 0) return;
  WiFiClient client;
  HTTPClient http;
  char url[48];
  snprintf(url, sizeof(url), "http://%s/relay/0?turn=%s", ip, on ? "on" : "off");
  http.setConnectTimeout(1000);
  http.setTimeout(1500);
  if (http.begin(client, url)) {
    int code = http.GET();
    Serial.printf("[Shelly] %s -> HTTP %d\n", url, code);
    http.end();
  } else {
    Serial.printf("[Shelly] http.begin() mislukt voor %s\n", url);
  }
}

// ============== v1.30: EDIMAX SP-2101W (firmware 1.03) ==============
// Eén opdracht: POST van <CMD id="get|setup">...</CMD> naar /smartplug.cgi. true = HTTP 200.
static bool edimaxPost(const char *ip, const char *id, const char *body, String &resp) {
  WiFiClient client; HTTPClient http;
  char url[56]; snprintf(url, sizeof(url), "http://%s:10000/smartplug.cgi", ip);
  http.setConnectTimeout(1000); http.setTimeout(3000);
  if (!http.begin(client, url)) return false;
  http.setAuthorization(EDIMAX_USER, EDIMAX_PASS);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");   // zoals curl -d (getest 23/12)
  String x = "<?xml version=\"1.0\" encoding=\"UTF8\"?><SMARTPLUG id=\"edimax\"><CMD id=\"";
  x += id; x += "\">"; x += body; x += "</CMD></SMARTPLUG>";
  int code = http.POST(x);
  resp = (code == 200) ? http.getString() : String();
  http.end();
  return code == 200;
}
static bool edimaxSwitch(const char *ip, bool on) {
  String resp;
  bool ok = edimaxPost(ip, "setup", on ? "<Device.System.Power.State>ON</Device.System.Power.State>"
                                       : "<Device.System.Power.State>OFF</Device.System.Power.State>", resp);
  ok = ok && resp.indexOf(">OK<") >= 0;
  Serial.printf("[Edimax] %s %s -> %s\n", ip, on ? "aan" : "uit", ok ? "OK" : "mislukt");
  return ok;
}
// Toestand (aan/uit) en vermogen (W; NAN als enkel de meting mislukt). false = geen geldig antwoord.
static bool edimaxRead(const char *ip, bool &on, float &w) {
  String resp;
  if (!edimaxPost(ip, "get", "<Device.System.Power.State></Device.System.Power.State>", resp)) return false;
  int a = resp.indexOf("<Device.System.Power.State>");
  if (a < 0) return false;
  a += 27;
  if (resp.startsWith("ON", a)) on = true;
  else if (resp.startsWith("OFF", a)) on = false;
  else return false;
  w = on ? NAN : 0.0f;
  if (on && edimaxPost(ip, "get", "<NOW_POWER><Device.System.Power.NowPower></Device.System.Power.NowPower></NOW_POWER>", resp)) {
    a = resp.indexOf("<Device.System.Power.NowPower>");
    if (a >= 0) { char c = resp[a + 30]; if (c >= '0' && c <= '9') w = resp.substring(a + 30).toFloat(); }
  }
  return true;
}

void sendShellyForPixel(int idx, bool on) {
  for (int i = 0; i < shelly_count[idx]; i++) {
    if (sh_edimax[idx][i]) edi_off_retry[idx][i] = !edimaxSwitch(shelly_ip[idx][i], on) && !on;   // v1.30
    else sendShellyCommand(shelly_ip[idx][i], on);
  }
}

// v1.30: pixel (vanaf 1) vanuit de loop zetten en bewaren; de rand-detectie in loop() stuurt de stopcontacten.
static void pixelSetFromLoop(int idx, bool on) {
  if (idx < 1 || idx >= pixels_num || pixel_on[idx] == on) return;
  pixel_on[idx] = on;
  char okey[24]; snprintf(okey, sizeof(okey), "pixel_on_%d", idx);
  Preferences pl;
  if (pl.begin("sjalay-cfg", false)) { pl.putBool(okey, on); pl.end(); }
}
// v1.30: automatisch uit na pixel_off_min minuten. Elke loop-cyclus, vóór het versturen.
void pixelAutoOff() {
  for (int i = 1; i < pixels_num; i++) {
    if (!pixel_on[i]) { pixel_timing[i] = false; continue; }
    if (!pixel_timing[i]) { pixel_on_ms[i] = millis(); pixel_timing[i] = true; }
    if (pixel_off_min[i] > 0 && millis() - pixel_on_ms[i] >= (unsigned long)pixel_off_min[i] * 60000UL) {
      Serial.printf("[PIX] pixel %d automatisch uit na %d min\n", i, pixel_off_min[i]);
      pixelSetFromLoop(i, false);
      pixel_timing[i] = false;
    }
  }
}

// Bouwt het label-achtervoegsel voor de statuspagina, bv. " → Keukenlamp, Tafellamp".
void buildShellyLabel(int idx, char *out, size_t outsize) {
  out[0] = '\0';
  if (idx < 0 || idx >= MAX_PIXELS || shelly_count[idx] == 0) return;
  char tmp[128] = "";
  strlcat(tmp, " <span style=\"font-size:10px;color:#888;\">&rarr; ", sizeof(tmp));
  for (int i = 0; i < shelly_count[idx]; i++) {
    if (i > 0) strlcat(tmp, ", ", sizeof(tmp));
    strlcat(tmp, shelly_nick[idx][i], sizeof(tmp));
  }
  strlcat(tmp, "</span>", sizeof(tmp));
  strlcpy(out, tmp, outsize);
}

// ============== v1.21: VERBRUIK LAMPEN (Shelly-metingen) ==============
// Getal na "key": in een JSON-tekst vanaf positie from; NAN als het ontbreekt.
static float shJsonNum(const String &b, const char *key, int from = 0) {
  int i = b.indexOf(key, from);
  if (i < 0) return NAN;
  i += strlen(key);
  while (i < (int)b.length() && (b[i] == ' ' || b[i] == ':')) i++;
  if (i >= (int)b.length()) return NAN;
  char c = b[i];
  if (!(c == '-' || c == '.' || (c >= '0' && c <= '9'))) return NAN;
  return b.substring(i).toFloat();
}
void lampSave() {
  float sum = 0;
  for (int i = 0; i < MAX_PIXELS; i++) sum += lamp_wh[i];
  if (sum == lamp_saved_sum) return;
  Preferences pl;
  if (!pl.begin("sjalay-cfg", false)) return;
  pl.putBytes("lw_px", lamp_wh, sizeof(lamp_wh));
  pl.end();
  lamp_saved_sum = sum;
}
// Eén Shelly uitlezen: vermogen (W) en teller (Wh). true = gelukt.
static bool shellyRead(const char *ip, uint8_t &gen, float &w, float &wh) {
  for (int attempt = 0; attempt < 2; attempt++) {
    bool rpc = (gen != 1);
    char url[64];
    if (rpc) snprintf(url, sizeof(url), "http://%s/rpc/Switch.GetStatus?id=0", ip);
    else     snprintf(url, sizeof(url), "http://%s/meter/0", ip);
    WiFiClient client; HTTPClient http;
    http.setConnectTimeout(1000); http.setTimeout(1500);
    if (!http.begin(client, url)) return false;
    int code = http.GET();
    String b = (code == 200) ? http.getString() : String();
    http.end();
    if (code == 200) {
      if (rpc) {                                   // {"apower":12.3,...,"aenergy":{"total":123.456,...}}
        int a = b.indexOf("\"aenergy\"");
        w = shJsonNum(b, "\"apower\"");
        wh = (a >= 0) ? shJsonNum(b, "\"total\"", a) : NAN;
      } else {                                     // {"power":12.3,...,"total":7420} (total in watt-minuten)
        w = shJsonNum(b, "\"power\"");
        float wmin = shJsonNum(b, "\"total\"");
        wh = isnan(wmin) ? NAN : wmin / 60.0f;
      }
      if (isnan(w)) return false;                  // Shelly zonder meting
      gen = rpc ? 2 : 1;
      return true;
    }
    if (rpc && gen == 0 && code == 404) { gen = 1; continue; }   // Gen1: geen /rpc -> /meter/0 proberen
    return false;
  }
  return false;
}
// In loop(): telkens één Shelly, zodat elke Shelly één keer per minuut aan de beurt komt.
void lampPoll() {
  unsigned long now = millis();
  if (lamp_reset_req >= 0) {
    long t = lamp_reset_req; lamp_reset_req = -1;
    for (int i = 0; i < MAX_PIXELS; i++) lamp_wh[i] = 0;
    lamp_reset_t = t; lamp_saved_sum = -1;
    lampSave();
    Preferences pl; if (pl.begin("sjalay-cfg", false)) { pl.putLong("lw_rst", lamp_reset_t); pl.end(); }
    Serial.println("[LAMP] verbruik op 0");
  }
  if (ap_mode_active || WiFi.status() != WL_CONNECTED) return;
  if (lamp_next_ms != 0 && (long)(now - lamp_next_ms) < 0) return;
  const int total = MAX_PIXELS * MAX_SHELLY_PER_PIXEL;
  for (int n = 0; n < total; n++) {                // volgende geconfigureerde Shelly zoeken
    if (lamp_poll_idx == 0) {                      // begin van een ronde: hoogstens één ronde per minuut
      if (lamp_cycle_ms != 0 && now - lamp_cycle_ms < LAMP_POLL_MS) { lamp_next_ms = lamp_cycle_ms + LAMP_POLL_MS; return; }
      lamp_cycle_ms = now ? now : 1;
    }
    int k = lamp_poll_idx; lamp_poll_idx = (lamp_poll_idx + 1) % total;
    int px = k / MAX_SHELLY_PER_PIXEL, sl = k % MAX_SHELLY_PER_PIXEL;
    if (px >= pixels_num || sl >= shelly_count[px]) continue;
    setStage(STG_SHELLY);
    float w, wh;
    if (sh_edimax[px][sl]) {                       // v1.30: Edimax: toestand volgen + vermogen optellen
      bool before = pixel_on[px], st = false;
      if (edimaxRead(shelly_ip[px][sl], st, w)) {
        unsigned long t = millis();
        if (!isnan(w)) {
          if (sh_ok_ms[px][sl] && t - sh_ok_ms[px][sl] < LAMP_FRESH_MS)
            lamp_wh[px] += w * (float)(t - sh_ok_ms[px][sl]) / 3600000.0f;
          sh_ok_ms[px][sl] = t ? t : 1;
        }
        sh_w[px][sl] = w;
        // Enkel volgen als er intussen niets bediend werd op de webpagina
        if (pixel_on[px] == before && prev_pixel_on[px] == before) {
          if (!st) edi_off_retry[px][sl] = false;
          if (st && edi_off_retry[px][sl]) edi_off_retry[px][sl] = !edimaxSwitch(shelly_ip[px][sl], false);
          else if (px >= 1 && st != before) pixelSetFromLoop(px, st);
        }
      } else sh_w[px][sl] = NAN;
    } else if (shellyRead(shelly_ip[px][sl], sh_gen[px][sl], w, wh)) {
      sh_w[px][sl] = w;
      sh_ok_ms[px][sl] = millis();
      if (!isnan(wh)) {
        float last = sh_last_wh[px][sl];
        if (last >= 0) {
          float d = wh - last;
          if (d >= 0 && d < 200.0f) lamp_wh[px] += d;     // normale toename (max. 200 Wh per minuut)
          else if (d < 0) lamp_wh[px] += wh;              // Shelly-teller herstart: enkel de nieuwe stand
        }
        sh_last_wh[px][sl] = wh;
      }
    } else {
      sh_w[px][sl] = NAN;
    }
    lamp_next_ms = millis() + 1000UL;              // 1 s tot de volgende Shelly
    if (lamp_next_ms == 0) lamp_next_ms = 1;
    return;
  }
  lamp_next_ms = now + LAMP_POLL_MS;               // geen Shelly's ingesteld
}
// Vermogen nu van één lamp (som van zijn Shelly's); NAN als geen enkele recente meting.
static float lampW(int px) {
  float sum = 0; bool any = false;
  for (int s2 = 0; s2 < shelly_count[px]; s2++)
    if (sh_ok_ms[px][s2] && millis() - sh_ok_ms[px][s2] < LAMP_FRESH_MS && !isnan(sh_w[px][s2])) { sum += sh_w[px][s2]; any = true; }
  return any ? sum : NAN;
}
static bool lampAnyShelly() {
  for (int i = 0; i < pixels_num; i++) if (shelly_count[i] > 0) return true;
  return false;
}

// ============== v1.4 DIAGNOSE-HELPERS ==============
const char* resetReasonText() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:   return "POWERON";
    case ESP_RST_EXT:       return "EXT";
    case ESP_RST_SW:        return "SW";
    case ESP_RST_PANIC:     return "PANIC";
    case ESP_RST_INT_WDT:   return "INT_WDT";
    case ESP_RST_TASK_WDT:  return "TASK_WDT";
    case ESP_RST_WDT:       return "WDT";
    case ESP_RST_DEEPSLEEP: return "DEEPSLEEP";
    case ESP_RST_BROWNOUT:  return "BROWNOUT";
    default:                return "ANDERS";
  }
}

// Rol-sensor als JSON-waarde: "null" als niet toegewezen of defect, anders 1 decimaal
void dsRoleJson(char* out, size_t n, int idx) {
  if (idx < 0 || idx >= ds_count || ds_fail_streak[idx] >= DS_FAIL_THRESHOLD) {
    strlcpy(out, "null", n);
  } else {
    snprintf(out, n, "%.1f", temp_ds_arr[idx]);
  }
}

// Rol-label voor /advanced
const char* dsRoleLabel(int i) {
  if (i == ds_primary) return " (kamer)";
  if (i == ds_boiler)  return " (boiler)";
  if (i == ds_cellar)  return " (kelder)";
  if (i == ds_pump)    return " (CV-aanvoer)";
  if (i == ds_return)  return " (SWW-aanvoer)";
  return "";
}

// v1.14d: bij een vast IP de DNS nakijken; leeg (0.0.0.0) -> opnieuw zetten (router + 8.8.8.8)
void checkStaticDns() {
  if (!static_ip_used || WiFi.status() != WL_CONNECTED) return;
  if (WiFi.dnsIP(0) == IPAddress(0, 0, 0, 0)) {
    WiFi.setDNS(static_gw, DNS_BACKUP);
    Serial.printf("[DNS] was leeg -> opnieuw gezet: %s + %s\n", WiFi.dnsIP(0).toString().c_str(), WiFi.dnsIP(1).toString().c_str());
  }
}

// ============== v1.16: CONFIG-EXPORT /config.json ==============
void cfgPrintJsonStr(AsyncResponseStream *p, const char *v) {
  p->print('"');
  for (const char *c = v; *c; c++) {
    if (*c == '"' || *c == '\\') { p->print('\\'); p->print(*c); }
    else if ((uint8_t)*c < 0x20) p->printf("\\u%04x", (uint8_t)*c);
    else p->print(*c);
  }
  p->print('"');
}

// Eén sleutel uitschrijven: "key": { "label": "...", "value": ... }
void cfgPrintEntry(AsyncResponseStream *p, nvs_handle_t h, const char *key, nvs_type_t type, const char *label, char kind, bool &first) {
  p->print(first ? "\n    " : ",\n    ");
  first = false;
  cfgPrintJsonStr(p, key);
  p->print(": { \"label\": ");
  cfgPrintJsonStr(p, label);
  p->print(", \"value\": ");
  switch (type) {
    case NVS_TYPE_U8:  { uint8_t v = 0;  nvs_get_u8(h, key, &v);  p->printf("%u", (unsigned)v); break; }
    case NVS_TYPE_I8:  { int8_t v = 0;   nvs_get_i8(h, key, &v);  p->printf("%d", (int)v); break; }
    case NVS_TYPE_U16: { uint16_t v = 0; nvs_get_u16(h, key, &v); p->printf("%u", (unsigned)v); break; }
    case NVS_TYPE_I16: { int16_t v = 0;  nvs_get_i16(h, key, &v); p->printf("%d", (int)v); break; }
    case NVS_TYPE_U32: { uint32_t v = 0; nvs_get_u32(h, key, &v); p->printf("%lu", (unsigned long)v); break; }
    case NVS_TYPE_I32: { int32_t v = 0;  nvs_get_i32(h, key, &v); p->printf("%ld", (long)v); break; }
    case NVS_TYPE_STR: {
      size_t len = 0;
      if (nvs_get_str(h, key, NULL, &len) != ESP_OK || len == 0 || len > 512) { p->print("\"\""); break; }
      char *buf = (char *)malloc(len);
      if (!buf) { p->print("null"); break; }
      nvs_get_str(h, key, buf, &len);
      if (kind == 'x') p->print(buf[0] ? "\"***\"" : "\"\"");
      else cfgPrintJsonStr(p, buf);
      free(buf);
      break;
    }
    case NVS_TYPE_BLOB: {
      uint8_t b[32]; size_t len = sizeof(b);
      if (nvs_get_blob(h, key, b, &len) != ESP_OK) { p->print("null"); break; }
      if (kind == 'f' && len == 4) { float f; memcpy(&f, b, 4); p->printf("%.2f", f); break; }
      p->print('"');
      for (size_t i = 0; i < len; i++) p->printf("%02X", b[i]);
      p->print('"');
      break;
    }
    default: p->print("null"); break;
  }
  p->print(" }");
}

void handleConfigExport(AsyncWebServerRequest *request) {
  // datum komt van de browser (?d=JJJJ-MM-DD); de controller heeft geen klok
  char date[11] = "";
  if (request->hasParam("d")) {
    String d = request->getParam("d")->value();
    int n = 0;
    for (unsigned i = 0; i < d.length() && n < 10; i++) { char c = d[i]; if ((c >= '0' && c <= '9') || c == '-') date[n++] = c; }
    date[n] = 0;
  }
  // alle sleutels van de naamruimte verzamelen
  const int MAXK = 160;
  struct K { char key[16]; nvs_type_t type; bool done; };
  K *keys = (K *)malloc(sizeof(K) * MAXK);
  if (!keys) { request->send(500, "text/plain", "geen geheugen"); return; }
  int nk = 0;
  nvs_iterator_t it = NULL;
  esp_err_t res = nvs_entry_find(NVS_DEFAULT_PART_NAME, "sjalay-cfg", NVS_TYPE_ANY, &it);
  while (res == ESP_OK && nk < MAXK) {
    nvs_entry_info_t info;
    nvs_entry_info(it, &info);
    strlcpy(keys[nk].key, info.key, sizeof(keys[nk].key));
    keys[nk].type = info.type; keys[nk].done = false; nk++;
    res = nvs_entry_next(&it);
  }
  nvs_release_iterator(it);
  nvs_handle_t h;
  if (nvs_open("sjalay-cfg", NVS_READONLY, &h) != ESP_OK) { free(keys); request->send(500, "text/plain", "NVS niet leesbaar"); return; }

  AsyncResponseStream *p = request->beginResponseStream("application/json");
  if (request->hasParam("dl")) {
    char fn[96], rn[48]; int n = 0;
    for (const char *c = room_id; *c && n < 40; c++) if (isalnum((uint8_t)*c) || *c == '-' || *c == '_') rn[n++] = *c;
    rn[n] = 0;
    snprintf(fn, sizeof(fn), "attachment; filename=\"%s_config%s%s.json\"", rn[0] ? rn : "controller", date[0] ? "_" : "", date);
    p->addHeader("Content-Disposition", fn);
  }
  p->print("{\n  \"room\": "); cfgPrintJsonStr(p, room_id);
  p->print(",\n  \"version\": \"" VH_VERSION "\"");
  p->print(",\n  \"date\": "); cfgPrintJsonStr(p, date);
  p->print(",\n  \"mac\": "); cfgPrintJsonStr(p, mac_address);
  p->printf(",\n  \"ip\": \"%s\"", WiFi.localIP().toString().c_str());
  p->print(",\n  \"nvs\": {");
  bool first = true;
  char kbuf[20], lbuf[72];
  for (int t = 0; t < CFG_LABELS_N; t++) {
    const CfgLabel &L = CFG_LABELS[t];
    size_t kl = strlen(L.key);
    if (kl && L.key[kl - 1] == '*') {            // reeks: key0, key1, ...
      for (int idx = 0; idx < 64; idx++) {
        snprintf(kbuf, sizeof(kbuf), "%.*s%d", (int)(kl - 1), L.key, idx);
        for (int i = 0; i < nk; i++) if (!keys[i].done && !strcmp(keys[i].key, kbuf)) {
          snprintf(lbuf, sizeof(lbuf), L.label, idx);
          cfgPrintEntry(p, h, kbuf, keys[i].type, lbuf, L.kind, first);
          keys[i].done = true;
        }
      }
    } else {
      for (int i = 0; i < nk; i++) if (!keys[i].done && !strcmp(keys[i].key, L.key)) {
        cfgPrintEntry(p, h, L.key, keys[i].type, L.label, L.kind, first);
        keys[i].done = true;
      }
    }
  }
  for (int i = 0; i < nk; i++) if (!keys[i].done) cfgPrintEntry(p, h, keys[i].key, keys[i].type, "(geen label)", 's', first);
  p->print("\n  }\n}\n");
  nvs_close(h);
  free(keys);
  request->send(p);
}

// v1.17: sleutel opzoeken in de labeltabel (ook reeksen zoals pixel_nick_3). Geeft de index of -1.
int cfgFindLabel(const char *key) {
  for (int t = 0; t < CFG_LABELS_N; t++) {
    const char *k = CFG_LABELS[t].key;
    size_t kl = strlen(k);
    if (kl && k[kl - 1] == '*') {
      if (strncmp(key, k, kl - 1) != 0) continue;
      const char *d = key + kl - 1;
      if (!*d) continue;
      bool digits = true;
      for (; *d; d++) if (*d < '0' || *d > '9') { digits = false; break; }
      if (digits) return t;
    } else if (!strcmp(key, k)) return t;
  }
  return -1;
}

// v1.23: 16 hex-tekens -> 8 bytes
bool hexToAddr(const String &h, uint8_t *out) {
  if (h.length() != 16) return false;
  for (int j = 0; j < 8; j++) {
    char b[3] = {h[2 * j], h[2 * j + 1], 0};
    char *e; long v = strtol(b, &e, 16);
    if (*e) return false;
    out[j] = (uint8_t)v;
  }
  return true;
}

// v1.17: POST /config_restore, veld "cfg" = regels "sleutel<TAB>waarde" (de browser zet het JSON-bestand om).
// v1.23: DS18B20-namen en -rollen gaan via het adres naar de juiste sensor van deze controller.
void handleConfigRestore(AsyncWebServerRequest *request) {
  if (!request->hasParam("cfg", true)) { request->send(400, "text/plain", "Geen gegevens ontvangen."); return; }
  String cfg = request->getParam("cfg", true)->value();
  int ok = 0, skipped = 0;
  String skip;
  // v1.23: DS-gegevens uit het bestand eerst verzamelen, daarna via het adres koppelen
  const int FMAX = 16;
  uint8_t f_addr[FMAX][8]; bool f_has[FMAX] = {false};
  String f_nick[FMAX];
  const char* rkeys[5] = {"ds_primary", "ds_boiler", "ds_cellar", "ds_pump", "ds_return"};
  int f_role[5]; bool f_role_has[5] = {false};
  preferences.begin("sjalay-cfg", false);
  int pos = 0;
  while (pos < (int)cfg.length()) {
    int nl = cfg.indexOf('\n', pos);
    if (nl < 0) nl = cfg.length();
    String line = cfg.substring(pos, nl);
    pos = nl + 1;
    line.replace("\r", "");
    int tab = line.indexOf('\t');
    if (tab <= 0) continue;
    String key = line.substring(0, tab), val = line.substring(tab + 1);
    if (key.startsWith("ds_addr_") || key.startsWith("ds_nick_")) {
      int k = key.substring(8).toInt();
      if (k >= 0 && k < FMAX) {
        if (key[3] == 'a') f_has[k] = hexToAddr(val, f_addr[k]);
        else f_nick[k] = val;
      }
      continue;
    }
    { int r = -1; for (int q = 0; q < 5; q++) if (key == rkeys[q]) r = q;
      if (r >= 0) { f_role[r] = val.toInt(); f_role_has[r] = true; continue; } }
    int t = (key.length() <= 15) ? cfgFindLabel(key.c_str()) : -1;
    char rt = (t >= 0) ? CFG_LABELS[t].rt : '-';
    if (rt == '-' || val == "***") { skipped++; if (skip.length() < 300) { skip += skip.length() ? ", " : ""; skip += key; } continue; }
    switch (rt) {
      case 'b': preferences.putBool(key.c_str(), val.toInt() != 0 || val == "true"); break;
      case 'i': preferences.putInt(key.c_str(), val.toInt()); break;
      case 'c': preferences.putUChar(key.c_str(), (uint8_t)constrain(val.toInt(), 0, 255)); break;
      case 'f': preferences.putFloat(key.c_str(), val.toFloat()); break;
      default:  preferences.putString(key.c_str(), val); break;
    }
    ok++;
  }
  // v1.23: DS-koppeling. Bestandsnummer k -> nummer j van de sensor met hetzelfde adres op deze controller.
  int map[FMAX]; int matched = 0; bool anyAddr = false;
  for (int k = 0; k < FMAX; k++) {
    map[k] = -1;
    if (f_has[k]) { anyAddr = true; for (int j = 0; j < ds_count; j++) if (!memcmp(f_addr[k], ds_addrs[j], 8)) { map[k] = j; matched++; break; } }
  }
  if (!anyAddr) for (int k = 0; k < FMAX; k++) map[k] = (k < ds_count) ? k : -1;   // oud bestand: op nummer
  int dsn = 0;
  for (int k = 0; k < FMAX; k++) if (map[k] >= 0 && f_nick[k].length()) {
    char nkey[16]; snprintf(nkey, sizeof(nkey), "ds_nick_%d", map[k]);
    preferences.putString(nkey, f_nick[k]); dsn++;
  }
  for (int r = 0; r < 5; r++) if (f_role_has[r]) {
    int k = f_role[r];
    int j = (k >= 0 && k < FMAX) ? map[k] : -1;
    if (r == 0 && j < 0) continue;                         // kamersensor onbekend: huidige keuze houden
    preferences.putInt(rkeys[r], j); dsn++;
  }
  ok += dsn;
  preferences.end();
  Serial.printf("[CONFIG] %d instellingen teruggezet (DS: %d sensoren herkend op adres), %d overgeslagen\n", ok, matched, skipped);
  char msg[480];
  snprintf(msg, sizeof(msg), "%d instellingen teruggezet (DS18B20: %d sensoren herkend op adres). Niet teruggezet (%d): %s. De controller herstart nu.",
           ok, matched, skipped, skip.length() ? skip.c_str() : "-");
  request->send(200, "text/plain", msg);
  if (ok > 0) ota_restart_at = millis() + 3000UL;   // herstart vanuit loop(), zoals na een OTA
}

// ============== v1.15: LOGIN EN BEVEILIGING ==============
bool authActive() { return auth_user[0] != 0 && auth_pass[0] != 0 && !ap_mode_active; }

uint32_t clientIp4(AsyncWebServerRequest *r) {
  IPAddress ip = r->client()->remoteIP();
  if (ip.type() != IPv4) return 0;
  return (uint32_t)ip;
}

// Komt het verzoek van het eigen netwerk (zelfde subnet als de controller)?
bool isLocalClient(AsyncWebServerRequest *r) {
  if (ap_mode_active) return true;
  IPAddress rip = r->client()->remoteIP();
  if (rip.type() != IPv4) return false;
  IPAddress lip = WiFi.localIP(), m = WiFi.subnetMask();
  for (int i = 0; i < 4; i++) if ((rip[i] & m[i]) != (lip[i] & m[i])) return false;
  return true;
}

int authSlotFor(uint32_t ip, bool create) {
  int free_i = -1, oldest_i = 0;
  for (int i = 0; i < 8; i++) {
    if (auth_slots[i].ip == ip && ip != 0) return i;
    if (auth_slots[i].ip == 0 && free_i < 0) free_i = i;
    if (auth_slots[i].until < auth_slots[oldest_i].until) oldest_i = i;
  }
  if (!create) return -1;
  int i = (free_i >= 0) ? free_i : oldest_i;
  auth_slots[i].ip = ip; auth_slots[i].fails = 0; auth_slots[i].until = 0;
  return i;
}

bool authBlocked(uint32_t ip) {
  int i = authSlotFor(ip, false);
  return i >= 0 && auth_slots[i].until != 0 && (long)(auth_slots[i].until - millis()) > 0;
}

// Mag dit verzoek door? Zo niet: antwoordt zelf (login vragen of 429) en geeft false.
bool authAllowed(AsyncWebServerRequest *r, uint8_t level) {
  if (level == ACC_OPEN || !authActive()) return true;
  if (level == ACC_USER && (auth_ext_open || isLocalClient(r))) return true;
  uint32_t ip = clientIp4(r);
  if (authBlocked(ip)) {
    r->send(429, "text/plain", "Te veel foute pogingen. Probeer over 5 minuten opnieuw.");
    return false;
  }
  if (r->authenticate(auth_user, auth_pass, AUTH_REALM, false)) {
    int i = authSlotFor(ip, false);
    if (i >= 0) auth_slots[i].fails = 0;
    return true;
  }
  if (r->hasHeader("Authorization")) {          // echte (foute) poging, niet de eerste vraag
    auth_fail_total++;
    int i = authSlotFor(ip, true);
    if (++auth_slots[i].fails >= AUTH_MAX_FAILS) {
      auth_slots[i].fails = 0;
      auth_slots[i].until = millis() + AUTH_BLOCK_MS;
      if (auth_slots[i].until == 0) auth_slots[i].until = 1;
      auth_block_total++;
      Serial.printf("[LOGIN] %s geblokkeerd voor 5 min\n", r->client()->remoteIP().toString().c_str());
      r->send(429, "text/plain", "Te veel foute pogingen. Probeer over 5 minuten opnieuw.");
      return false;
    }
  }
  r->requestAuthentication(AUTH_REALM, true);
  return false;
}

// Zelfde controle zonder te antwoorden of te tellen (voor de OTA-upload, die in stukken binnenkomt).
bool authQuiet(AsyncWebServerRequest *r) {
  if (!authActive()) return true;
  if (authBlocked(clientIp4(r))) return false;
  return r->authenticate(auth_user, auth_pass, AUTH_REALM, false);
}

// ============== GOOGLE SHEETS: POST /json elke 5 min ==============
void postToGoogleSheets() {
  sheets_last_post = millis();
  setStage(STG_POST);
  if (strlen(gas_url) == 0) return;
  if (WiFi.status() != WL_CONNECTED) { Serial.println("[Sheets] geen Wi-Fi, overgeslagen"); return; }

  WiFiClientSecure client;
  client.setInsecure();  // Apps Script gebruikt Google's publieke cert; geen pinning nodig voor dit doel
  HTTPClient http;
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);  // v1.5: Apps Script verwerkt de POST en antwoordt 302; de doorverwijzing volgen geeft enkel een nutteloze HTTP 400
  http.setTimeout(10000);  // v1.24: 10 s (was 5 s: Apps Script antwoordt soms pas na ±5 s, de rij stond er dan wel)
  unsigned long t0 = millis();
  if (!http.begin(client, gas_url)) {
    Serial.println("[Sheets] http.begin() mislukt (ongeldige URL?)");
    sheets_last_code = -1;
    sheets_fail_total++;
    return;
  }
  http.addHeader("Content-Type", "application/json");
  String payload = getJSON();
  sheets_last_code = http.POST(payload);
  http.end();
  sheets_last_ms = millis() - t0;
  if (sheets_last_code == HTTPC_ERROR_READ_TIMEOUT) sheets_slow_total++;   // v1.24: verstuurd, antwoord te laat
  else if (sheets_last_code != 200 && sheets_last_code != 302 && sheets_last_code != 303) sheets_fail_total++;
  Serial.printf("[Sheets] POST -> HTTP %d (%lu ms, %u fouten sinds boot)\n", sheets_last_code, sheets_last_ms, (unsigned)sheets_fail_total);
}
// ============== CRASH-LOG (NVS namespace "crash-log") ==============
void printLastCrashOnBoot() {
  Preferences crashPrefs;
  crashPrefs.begin("crash-log", true);
  char lastCrash[48];
  String tmp = crashPrefs.getString("reason", "geen");
  strlcpy(lastCrash, tmp.c_str(), sizeof(lastCrash));
  uint32_t crashCnt = crashPrefs.getUInt("count", 0);
  crashPrefs.end();
  if (crashCnt > 0) {
    Serial.printf("[BOOT] Vorige crash (#%u): %s\n", crashCnt, lastCrash);
  } else {
    Serial.println("[BOOT] Geen crashes geregistreerd.");
  }
}

void checkCrashLog() {
  uint32_t lb = ESP.getMaxAllocHeap();
  if (lb < 25000 && !crash_logged_this_episode) {
    crash_logged_this_episode = true;
    unsigned long uptime_sec = (millis() - boot_millis) / 1000;
    Preferences crashPrefs;
    crashPrefs.begin("crash-log", false);
    uint32_t cnt = crashPrefs.getUInt("count", 0) + 1;
    crashPrefs.putUInt("count", cnt);
    char reason[48];
    snprintf(reason, sizeof(reason), "heap %uKB @ %lus", lb/1024, uptime_sec);
    crashPrefs.putString("reason", reason);
    crashPrefs.end();
    Serial.printf("[HEAP] Largest block %u KB — crash-log geschreven (#%u)\n", lb/1024, cnt);
  } else if (lb >= 25000) {
    crash_logged_this_episode = false;
  }
}

uint32_t getCrashCount() {
  Preferences crashPrefs;
  crashPrefs.begin("crash-log", true);
  uint32_t cnt = crashPrefs.getUInt("count", 0);
  crashPrefs.end();
  return cnt;
}

// ============== JSON ==============
// Compact schema (v1.2) — zelfde stijl als het Zarlar-roomproject: korte positionele
// sleutels (a, b, c, ...), enkel "room" voluit. Dit ene schema voedt zowel de live-UI
// (/json, elke 3s op /advanced en /) als de Google Sheets-log (zelfde payload gepost).
// Leesbare namen staan enkel in het Apps Script / de sheet-kolomkoppen, niet hier.
// Bewust weggelaten t.o.v. de vorige (uitgebreide) versie: betrouwbaarheids-/fallback-
// vlaggen, tekstuele meldingen, IP/mDNS/crash/firmware (zelden/nooit live relevant),
// Auto/Handmatig-togglestatus en hysterese (enkel wijzigbaar via Settings, wat toch al
// een herstart+redirect veroorzaakt), en per-sensor-detail van niet-toegewezen
// DS18B20's. Die informatie blijft wel zichtbaar bij het laden van de pagina zelf.
// ============== v1.18: PROLIPHIX-THERMOSTAAT (web-API, OID's) ==============
// Lezen: POST /get "OID4.1.13=&...", antwoord "OID4.1.13=684&...". Schrijven: POST /pdp "OID4.1.5=680&submit=Submit".
// HTTP Basic-login. Temperaturen altijd in tiende graden Fahrenheit. Alles vanuit loop(), nooit vanuit een webhandler.
int plxC2F10(float c) { return (int)lroundf(c * 18.0f + 320.0f); }
// v1.26: temperatuur voor de landingspagina, met decimale komma ("21,2&deg;")
String degComma(float v) { String t = String(v, 1); t.replace(".", ","); return t + "&deg;"; }
// v1.28: setpoint zonder overbodige ",0" ("18&deg;", "18,5&deg;")
String degTxt(float v) { float r = roundf(v * 2.0f) / 2.0f; return (fabsf(r - roundf(r)) < 0.01f) ? String((int)roundf(r)) + "&deg;" : degComma(r); }
float plxF102C(int f) { return ((float)f / 10.0f - 32.0f) / 1.8f; }

// Eén POST; bij 401 één keer opnieuw (de Proliphix vraagt 20 min na de laatste toegang opnieuw de login).
int plxPost(const char *path, const String &body, String &out) {
  String url = String("http://") + plx_ip + path;
  int code = -1;
  for (int attempt = 0; attempt < 2; attempt++) {
    WiFiClient client;
    HTTPClient http;
    http.setConnectTimeout(1500);
    http.setTimeout(3000);
    if (!http.begin(client, url)) return -1;
    http.setAuthorization(plx_user, plx_pass);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    code = http.POST(body);
    if (code == 200) out = http.getString();
    http.end();
    if (code != 401) break;
  }
  return code;
}

// Waarde van "OIDx.y.z=" uit het antwoord; false als ze ontbreekt of FAILEDn is.
// De '=' hoort bij de sleutel, zodat OID4.1.1 niet matcht in OID4.1.12.
static bool plxVal(const String &b, const char *oid, int &v) {
  String k = String(oid) + "=";
  int i = b.indexOf(k);
  if (i < 0) return false;
  i += k.length();
  if (i >= (int)b.length()) return false;
  char c = b[i];
  if (!(c == '-' || (c >= '0' && c <= '9'))) return false;   // bv. FAILED6
  v = b.substring(i).toInt();
  return true;
}

// v1.18c: tekstwaarde (bv. toestelnaam) tot de volgende '&'; leeg als ze ontbreekt of FAILED is
static void plxStr(const String &b, const char *oid, char *out, size_t n) {
  out[0] = 0;
  String k = String(oid) + "=";
  int i = b.indexOf(k);
  if (i < 0) return;
  i += k.length();
  int e = b.indexOf('&', i);
  String v = (e < 0) ? b.substring(i) : b.substring(i, e);
  if (v.startsWith("FAILED")) return;
  v.replace("+", " ");
  strlcpy(out, v.c_str(), n);
}

// v1.20: uptime in seconden uit OID 2.1.1. Deze firmware geeft "u:mm:ss" (bv. "3:56:07"), mogelijk met dagen
// ervoor ("2 days, 3:56:07"); een gewoon getal = seconden (zoals de API belooft). -1 = onbekend.
static long plxUptime(const String &b) {
  char raw[48];
  plxStr(b, "OID2.1.1", raw, sizeof(raw));
  if (!raw[0]) return -1;
  long g[6]; int n = 0; bool colon = false;
  for (const char *c = raw; *c && n < 6; ) {
    if (*c == '%' && c[1] && c[2]) { c += 3; continue; }          // URL-codering (bv. %2C) overslaan
    if (*c == ':') colon = true;
    if (*c >= '0' && *c <= '9') { char *e; g[n++] = strtol(c, &e, 10); c = e; continue; }
    c++;
  }
  if (n == 0) return -1;
  if (!colon) return (n == 1) ? g[0] : -1;                         // enkel seconden
  if (n == 2) return g[0] * 3600L + g[1] * 60L;                   // u:mm
  long sec = g[n - 3] * 3600L + g[n - 2] * 60L + g[n - 1];        // u:mm:ss
  if (n >= 4) sec += g[n - 4] * 86400L;                           // dagen ervoor
  return sec;
}

// v1.24: herstart van de Proliphix tellen. Opstartmoment = klok van de Proliphix - uptime (beide uit de
// detaillezing). Later dan het bewaarde moment + 10 min = nieuwe herstart. Geen mail, enkel NVS + /advanced.
void plxCountRestart() {
  if (plx_clock <= 1000000000L || plx_uptime < 0) return;          // klok of uptime onbekend
  long boot = plx_clock - plx_uptime;
  if (plx_rb_last == 0) {                                          // eerste keer: beginpunt vastleggen, niet tellen
    plx_rb_last = boot; plx_rb_since = plx_clock;
  } else if (boot > plx_rb_last + 600L) {
    plx_rb_count++; plx_rb_last = boot;
    Serial.printf("[PLX] herstart gedetecteerd (#%u)\n", (unsigned)plx_rb_count);
  } else return;
  Preferences pr;
  if (pr.begin("sjalay-cfg", false)) {
    pr.putUInt("plx_rb", plx_rb_count); pr.putLong("plx_rbt", plx_rb_last); pr.putLong("plx_rbs", plx_rb_since); pr.end();
  }
}

void pollProliphix() {
  if (!plxActive()) { plx_res = 2; return; }
  if (ap_mode_active || WiFi.status() != WL_CONNECTED) return;
  if (plx_next_at != 0 && (long)(millis() - plx_next_at) < 0) return;
  setStage(STG_PLX);
  String resp;

  // 1) openstaande opdracht van de webpagina (laatste waarde wint)
  // v1.18d: één opdracht per keer, in deze volgorde: klok, alarmen wissen, hold, terug naar schema, setpoint
  if (plx_pend_clock != 0 || plx_pend_clear || plx_pend_hold || plx_pend_sd_slot != 0 || plx_pend_usage0) {
    String body;
    char what[24];
    uint8_t kind;
    if (plx_pend_clock != 0) {
      long t = plx_pend_clock + (long)((millis() - plx_pend_clock_ms) / 1000UL);
      body = String("OID2.5.1=") + t + "&submit=Submit";
      strlcpy(what, "klok gelijkgezet", sizeof(what)); kind = 1;
    } else if (plx_pend_clear) {
      body = "OID4.2.11=3&OID4.2.13=3&OID4.2.9=3&submit=Submit";
      strlcpy(what, "alarmen gewist", sizeof(what)); kind = 2;
    } else if (plx_pend_sd_slot != 0) {   // v1.18e
      int k = plx_pend_sd_slot;
      body = "";
      for (int f = 0; f < 5; f++) { body += "OID4.4.4."; body += (f + 2); body += "."; body += k; body += "="; body += plx_pend_sd_vals[f]; body += "&"; }
      body += "submit=Submit";
      snprintf(what, sizeof(what), "verhuurperiode %d %s", k, plx_pend_sd_vals[4] ? "gezet" : "gewist"); kind = 4;
    } else if (plx_pend_usage0) {         // v1.18e
      body = "OID4.5.1=0&submit=Submit";
      strlcpy(what, "branduren op 0", sizeof(what)); kind = 5;
    } else {
      body = "OID4.1.9=2&submit=Submit";
      strlcpy(what, "hold (vast)", sizeof(what)); kind = 3;
    }
    int code = plxPost("/pdp", body, resp);
    plx_last_code = code;
    bool ok = (code == 200 && resp.indexOf("FAILED") < 0);
    if (ok || ++plx_pend_tries >= 3) {
      if (kind == 1) plx_pend_clock = 0; else if (kind == 2) plx_pend_clear = false;
      else if (kind == 4) plx_pend_sd_slot = 0; else if (kind == 5) plx_pend_usage0 = false; else plx_pend_hold = false;
      plx_pend_tries = 0;
    }
    snprintf(plx_last_cmd, sizeof(plx_last_cmd), "%s: %s", what, ok ? "OK" : "MISLUKT");
    Serial.printf("[PLX] %s (HTTP %d) %s\n", plx_last_cmd, code, ok ? "" : resp.c_str());
    if (!ok) plx_fail_total++;
    if (ok && kind == 4) plx_sd_need = 2;  // v1.18e: verhuurperiodes opnieuw lezen
    else if (ok) plx_det_req = true;       // details meteen opnieuw lezen (klok, alarmen, schema)
    plx_next_at = millis() + PLX_GAP_MS;
    if (plx_next_at == 0) plx_next_at = 1;
    return;
  }
  if (plx_pend_sched || plx_pend_sp10 != 0) {
    bool sched = plx_pend_sched;
    int sp10 = plx_pend_sp10;
    String body = sched ? String("OID4.1.9=1&submit=Submit") : (String("OID4.1.5=") + sp10 + "&submit=Submit");
    int code = plxPost("/pdp", body, resp);
    plx_last_code = code;
    bool ok = (code == 200 && resp.indexOf("FAILED") < 0);
    if (ok || ++plx_pend_tries >= 3) {
      if (sched) plx_pend_sched = false;
      if (!sched && plx_pend_sp10 == sp10) plx_pend_sp10 = 0;   // intussen geen nieuwe waarde gekozen
      plx_pend_tries = 0;
    }
    if (sched) snprintf(plx_last_cmd, sizeof(plx_last_cmd), "terug naar schema: %s", ok ? "OK" : "MISLUKT");
    else snprintf(plx_last_cmd, sizeof(plx_last_cmd), "setpoint %.1f °C: %s", plxF102C(sp10), ok ? "OK" : "MISLUKT");
    Serial.printf("[PLX] %s (HTTP %d) %s\n", plx_last_cmd, code, ok ? "" : resp.c_str());
    if (!ok) plx_fail_total++;
    plx_next_at = millis() + PLX_GAP_MS;   // daarna meteen opnieuw lezen
    if (plx_next_at == 0) plx_next_at = 1;
    return;
  }

  // 2) uitlezen: temp, setpoint, verwarmt, schemastatus, modus, periode.
  //    v1.18c: om het uur (of na "Vernieuwen") in hetzelfde verzoek ook de details -> nog steeds 1 verzoek per minuut.
  bool det = plx_det_req || plx_det_try == 0 || millis() - plx_det_try > PLX_DET_MS;
  if (det) { plx_det_try = millis(); if (plx_det_try == 0) plx_det_try = 1; plx_det_req = false; }
  String body = "OID4.1.13=&OID4.1.5=&OID4.1.2=&OID4.1.9=&OID4.1.1=&OID4.1.12=";
  int sdHalf = (!det && plx_sd_need > 0) ? (plx_sd_need == 2 ? 0 : 1) : -1;   // v1.18e: 10 vakjes per keer
  if (sdHalf >= 0)
    for (int k = sdHalf * 10 + 1; k <= sdHalf * 10 + 10; k++)
      for (int f = 2; f <= 6; f++) { body += "&OID4.4.4."; body += f; body += "."; body += k; body += "="; }
  if (det) {
    body += "&OID1.2=&OID2.7.1=&OID2.1.1=&OID2.5.1=&OID4.1.4=&OID4.1.11=&OID4.5.1=&OID4.5.6=";
    for (int i = 1; i <= 3; i++) { body += "&OID4.3.2."; body += i; body += "=&OID1.13.2."; body += i; body += "="; }
    for (int d = 1; d <= 7; d++) { body += "&OID4.4.3.2."; body += d; body += "="; }
    for (int c = 1; c <= 3; c++) for (int q = 1; q <= 4; q++) {
      body += "&OID4.4.1.3."; body += c; body += "."; body += q; body += "=";
      body += "&OID4.4.1.4."; body += c; body += "."; body += q; body += "=";
    }
  }
  int code = plxPost("/get", body, resp);
  plx_last_code = code;
  plx_next_at = millis() + PLX_POLL_MS;
  if (plx_next_at == 0) plx_next_at = 1;
  if (code != 200) {
    plx_res = (code == 401) ? 4 : 1; plx_fail_total++;
    if (det) { Serial.printf("[PLX] detaillezing mislukt (HTTP %d), volgende poging over een uur\n", code); plx_next_at = millis() + 5000UL; }   // gewone lezing kort daarna
    if (sdHalf >= 0) { plx_sd_need = 0; plx_next_at = millis() + 5000UL; }   // v1.18e: opnieuw bij de volgende detaillezing
    return;
  }
  int t, sp, hv;
  if (!plxVal(resp, "OID4.1.13", t) || !plxVal(resp, "OID4.1.5", sp) || !plxVal(resp, "OID4.1.2", hv)) {
    plx_res = 3; plx_fail_total++;
    Serial.printf("[PLX] ongeldig antwoord: %s\n", resp.c_str());
    return;
  }
  int sb = 0, md = 0, pr = 0;
  plxVal(resp, "OID4.1.9", sb); plxVal(resp, "OID4.1.1", md); plxVal(resp, "OID4.1.12", pr);
  plx_t = plxF102C(t);
  plx_sp = plxF102C(sp);
  plx_hvac = hv; plx_sbst = sb; plx_mode = md; plx_period = pr;
  plx_res = 0;
  plx_last_ok = millis();
  plx_ok_total++;
  if (det) {   // v1.18c
    int v; char k[20];
    plxStr(resp, "OID1.2", plx_name, sizeof(plx_name));
    plxStr(resp, "OID2.7.1", plx_model, sizeof(plx_model));
    plx_uptime = plxUptime(resp);   // v1.20: "u:mm:ss"
    plx_clock  = plxVal(resp, "OID2.5.1", v) ? v : -1;
    plx_fan    = plxVal(resp, "OID4.1.4", v) ? v : -1;
    plx_class  = plxVal(resp, "OID4.1.11", v) ? v : -1;
    plx_usage  = plxVal(resp, "OID4.5.1", v) ? v : -1;
    plx_usage_reset = plxVal(resp, "OID4.5.6", v) ? v : -1;
    for (int i = 0; i < 3; i++) {
      snprintf(k, sizeof(k), "OID4.3.2.%d", i + 1);  plx_sens[i]  = plxVal(resp, k, v) ? v : -9999;
      snprintf(k, sizeof(k), "OID1.13.2.%d", i + 1); plx_alarm[i] = plxVal(resp, k, v) ? v : 0;
    }
    for (int d = 0; d < 7; d++) { snprintf(k, sizeof(k), "OID4.4.3.2.%d", d + 1); plx_dayclass[d] = plxVal(resp, k, v) ? v : 0; }
    for (int c = 0; c < 3; c++) for (int q = 0; q < 4; q++) {
      snprintf(k, sizeof(k), "OID4.4.1.3.%d.%d", c + 1, q + 1); plx_pstart[c][q] = plxVal(resp, k, v) ? v : -1;
      snprintf(k, sizeof(k), "OID4.4.1.4.%d.%d", c + 1, q + 1); plx_pheat[c][q]  = plxVal(resp, k, v) ? v : -1;
    }
    plx_det_at = millis();
    plxCountRestart();   // v1.24
    plx_sd_need = 2;   // v1.18e: daarna de verhuurperiodes (2 x 10 vakjes, de volgende minuten)
    Serial.printf("[PLX] details gelezen (%u tekens)\n", (unsigned)resp.length());
  }
  if (sdHalf >= 0) {   // v1.18e
    int v; char k[20];
    for (int i = sdHalf * 10; i < sdHalf * 10 + 10; i++)
      for (int f = 0; f < 5; f++) { snprintf(k, sizeof(k), "OID4.4.4.%d.%d", f + 2, i + 1); plx_sd[i][f] = plxVal(resp, k, v) ? v : 0; }
    if (--plx_sd_need == 0) { plx_sd_at = millis(); Serial.println("[PLX] verhuurperiodes gelezen"); }
    plx_next_at = millis() + 5000UL;   // tweede helft kort daarna
  }
  // schuiver volgt het echte setpoint (enkel in RAM, niet in NVS), tenzij er nog een opdracht wacht
  if (plx_pend_sp10 == 0) heating_setpoint = constrain((int)lroundf(plx_sp), heat_min, 30);
  updateHeatingLogic();
}

// v1.25: volgend schemablok volgens het weekschema en de verhuurperiodes van de Proliphix.
// Geeft false als dat (nog) niet te bepalen is. per = 1..4 (ochtend/dag/avond/nacht), at = min na middernacht.
static int plxClassOn(long dn, int wday) {
  long y = 0; int m = 0, d = 0;
  { long z = dn + 719468L, era = (z >= 0 ? z : z - 146096L) / 146097L; long doe = z - era * 146097L;
    long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365; y = yoe + era * 400;
    long doy = doe - (365 * yoe + yoe / 4 - yoe / 100); long mp = (5 * doy + 2) / 153;
    d = (int)(doy - (153 * mp + 2) / 5 + 1); m = (int)(mp < 10 ? mp + 3 : mp - 9); if (m <= 2) y++; }
  if (plx_sd_at) for (int i = 0; i < 20; i++) {   // verhuurperiode gaat voor op het weekschema
    int16_t *v = plx_sd[i];
    if (!v[0] || v[4] < 1 || v[4] > 3) continue;
    long b0 = plxDays(v[2] ? v[2] : (int)y, v[1] ? v[1] : m, v[0]);
    if (dn >= b0 && dn < b0 + (v[3] > 0 ? v[3] : 1)) return v[4];
  }
  int c = plx_dayclass[wday];
  return (c >= 1 && c <= 3) ? c : 0;
}
bool plxNextPeriod(int &per, int &at, float &sp, int *cls = nullptr) {   // v1.28: cls = dagtype van dat blok
  if (!plx_det_at || plx_clock <= 0) return false;
  long now = plx_clock + (long)((millis() - plx_det_at) / 1000UL);
  long dn = now / 86400L; int nowMin = (int)((now % 86400L) / 60L);
  int wday = (int)((dn + 4) % 7);   // 1/1/1970 was een donderdag; 0 = zondag
  for (int k = 0; k < 2; k++) {
    int c = plxClassOn(dn + k, (wday + k) % 7);
    if (!c) return false;
    int best = -1;
    for (int q = 0; q < 4; q++) {
      int st = plx_pstart[c - 1][q];
      if (st < 0 || st >= 1440 || (k == 0 && st <= nowMin)) continue;
      if (best < 0 || st < plx_pstart[c - 1][best]) best = q;
    }
    if (best >= 0) {
      if (plx_pheat[c - 1][best] < 0) return false;
      per = best + 1; at = plx_pstart[c - 1][best]; sp = plxF102C(plx_pheat[c - 1][best]);
      if (cls) *cls = c;
      return true;
    }
  }
  return false;
}

// Tekst voor de schemastatus
const char* plxStatusText() {
  if (!plxFresh()) return plx_res == 4 ? "login geweigerd" : (plx_res == 3 ? "ongeldig antwoord" : "onbereikbaar");
  if (plx_mode == 1) return "staat UIT (Off)";
  if (plx_sbst == 3) return "tijdelijk aangepast";
  if (plx_sbst == 2) return "vast (hold)";
  return "volgt schema";
}

// ,"plx_..." in /json (enkel als de Proliphix actief is)
String plxJsonPart() {
  if (!plxActive()) return "";
  String o;
  bool f = plxFresh();
  char b[24];
  o += ",\"plx_ok\":"; o += f ? "1" : "0";
  o += ",\"plx_t\":";  if (f && !isnan(plx_t))  { snprintf(b, sizeof(b), "%.1f", plx_t);  o += b; } else o += "null";
  o += ",\"plx_sp\":"; if (f && !isnan(plx_sp)) { snprintf(b, sizeof(b), "%.1f", plx_sp); o += b; } else o += "null";
  o += ",\"plx_st\":"; o += f ? plx_sbst : 0;
  o += ",\"plx_md\":"; o += f ? plx_mode : 0;
  o += ",\"plx_tx\":\""; o += plxStatusText(); o += "\"";
  // v1.25: huidig blok (1-4, 5 hold, 6 override) en het volgende (blok, begintijd min, setpoint °C)
  o += ",\"plx_pr\":"; o += f ? plx_period : 0;
  { int np, nt; float ns;
    if (f && plx_sbst != 2 && plxNextPeriod(np, nt, ns)) {
      snprintf(b, sizeof(b), ",\"plx_np\":%d", np); o += b;   // v1.27: apart (samen paste niet in b[24])
      snprintf(b, sizeof(b), ",\"plx_nt\":%d", nt); o += b;
      snprintf(b, sizeof(b), ",\"plx_ns\":%.1f", ns); o += b;
    } else o += ",\"plx_np\":0";
  }
  // v1.18f: voor de Sheet en de mails (Apps Script v1.4)
  o += ",\"plx_bu\":"; if (plx_det_at && plx_usage >= 0) o += plx_usage; else o += "null";   // branduren (min, teller)
  o += ",\"plx_ck\":";                                                                        // klok Proliphix nu (lokaal, s)
  if (plx_det_at && plx_clock > 0) o += (long)(plx_clock + (long)((millis() - plx_det_at) / 1000UL)); else o += "null";
  uint16_t al = 0;
  unsigned long since = plx_last_ok ? millis() - plx_last_ok : millis() - boot_millis;
  if (since > 600000UL) al |= 1;                                    // 1: geen antwoord > 10 min (v1.24, was 1 u)
  if (plx_det_at && plx_alarm[0] == 3) al |= 2;                     // 2: laag-temperatuuralarm van de Proliphix
  if (f && plx_mode == 1) al |= 4;                                  // 4: Proliphix staat op Off (geen vorstbeveiliging!)
  // v1.24: bit 16 (herstart) niet meer: herstarts worden enkel geteld in NVS (plxCountRestart)
  if (f && plx_sbst == 2) al |= 32;                                 // 32: hold actief (herinnering na enkele dagen)
  o += ",\"plx_al\":"; o += al;
  return o;   // v1.18h: dsk staat nu bij de temperaturen in getJSON()
}

// ============== v1.14: HOMEWIZARD P1-METER ==============
// Getal na "key": in platte JSON; NAN als de key ontbreekt of null is. 'from'/'to' beperken het zoekgebied.
static float jsonNum(const String &s, const char *key, int from = 0, int to = -1) {
  String k = String("\"") + key + "\":";
  int i = s.indexOf(k, from);
  if (i < 0 || (to >= 0 && i > to)) return NAN;
  i += k.length();
  while (i < (int)s.length() && s[i] == ' ') i++;
  if (i >= (int)s.length()) return NAN;
  char c = s[i];
  if (c == '"') i++;                                  // getal als tekst ("123")
  c = s[i];
  if (!(c == '-' || (c >= '0' && c <= '9'))) return NAN;
  return strtof(s.c_str() + i, nullptr);
}
// Ruwe getal-tekst (bv. tijdstempel 261124230500) na "key": -> buf; leeg als niet gevonden.
static void jsonDigits(const String &s, const char *key, char *buf, size_t n, int from = 0, int to = -1) {
  buf[0] = '\0';
  String k = String("\"") + key + "\":";
  int i = s.indexOf(k, from);
  if (i < 0 || (to >= 0 && i > to)) return;
  i += k.length();
  while (i < (int)s.length() && (s[i] == ' ' || s[i] == '"')) i++;
  size_t j = 0;
  while (i < (int)s.length() && j + 1 < n && s[i] >= '0' && s[i] <= '9') buf[j++] = s[i++];
  buf[j] = '\0';
}

void pollP1() {
  if (p1_ip[0] == '\0') { p1_status = 2; return; }
  if (ap_mode_active || WiFi.status() != WL_CONNECTED) return;
  if (p1_last_try != 0 && millis() - p1_last_try < P1_POLL_MS) return;
  p1_last_try = millis();
  setStage(STG_P1);

  WiFiClient client;
  HTTPClient http;
  http.setConnectTimeout(1500);
  http.setTimeout(2000);
  String url = String("http://") + p1_ip + "/api/v1/data";
  if (!http.begin(client, url)) { p1_status = 1; p1_last_code = -1; p1_fail_total++; return; }
  p1_last_code = http.GET();
  if (p1_last_code != 200) {
    http.end();
    p1_status = 1; p1_fail_total++;
    return;
  }
  String b = http.getString();
  http.end();

  float w = jsonNum(b, "active_power_w");
  if (isnan(w)) { p1_status = 3; p1_fail_total++; return; }   // geen P1-data in het antwoord
  P1Data d;
  d.w   = w;
  d.w1  = jsonNum(b, "active_power_l1_w");
  d.w2  = jsonNum(b, "active_power_l2_w");
  d.w3  = jsonNum(b, "active_power_l3_w");
  d.it1 = jsonNum(b, "total_power_import_t1_kwh");
  d.it2 = jsonNum(b, "total_power_import_t2_kwh");
  d.et1 = jsonNum(b, "total_power_export_t1_kwh");
  d.et2 = jsonNum(b, "total_power_export_t2_kwh");
  d.tariff = jsonNum(b, "active_tariff");
  d.avg  = jsonNum(b, "active_power_average_w");
  d.peak = jsonNum(b, "montly_power_peak_w");            // sic: zo gespeld in de HomeWizard-API
  if (isnan(d.peak)) d.peak = jsonNum(b, "monthly_power_peak_w");
  d.u1 = jsonNum(b, "active_voltage_l1_v");
  d.u2 = jsonNum(b, "active_voltage_l2_v");
  d.u3 = jsonNum(b, "active_voltage_l3_v");
  d.i1 = jsonNum(b, "active_current_l1_a");
  d.i2 = jsonNum(b, "active_current_l2_a");
  d.i3 = jsonNum(b, "active_current_l3_a");
  d.pfail = jsonNum(b, "long_power_fail_count");
  d.wifi  = jsonNum(b, "wifi_strength");
  d.gas   = jsonNum(b, "total_gas_m3");
  jsonDigits(b, "gas_timestamp", d.gas_ts, sizeof(d.gas_ts));
  if (isnan(d.gas)) {                                     // nieuwere firmware: "external":[{"type":"gas_meter",...}]
    int t = b.indexOf("\"gas_meter\"");
    if (t >= 0) {
      int o = b.lastIndexOf('{', t), c = b.indexOf('}', t);
      d.gas = jsonNum(b, "value", o, c);
      jsonDigits(b, "timestamp", d.gas_ts, sizeof(d.gas_ts), o, c);
    }
  }
  // v1.25: gas brandt? (de gasmeter geeft om de 5 min een nieuwe stand met een nieuwe tijd)
  if (d.gas_ts[0] && strcmp(d.gas_ts, p1.gas_ts) != 0 && !isnan(d.gas)) {
    if (!isnan(p1.gas) && p1.gas_ts[0]) gas_burn = d.gas > p1.gas + 0.0005f;
    gas_upd_ms = millis();
  }
  p1 = d;
  p1_status = 0;
  p1_last_ok = millis();
  p1_ok_total++;
  p1DayTick();
}

// v1.25: verbruik per dag. Bij een nieuwe dag (meterklok) wordt het verbruik van de vorige dag "gisteren"
// (enkel als die vorige dag echt gisteren was) en worden de beginstanden opnieuw gezet (NVS, 1x per dag).
static long p1DaysOf(int32_t ymd) { return plxDays(2000 + ymd / 10000, (ymd / 100) % 100, ymd % 100); }
void p1DayTick() {
  if (strlen(p1.gas_ts) < 6) return;
  float imp = p1.it1 + p1.it2;
  if (isnan(imp) || isnan(p1.gas)) return;
  int32_t today = 0;
  for (int i = 0; i < 6; i++) { char c = p1.gas_ts[i]; if (c < '0' || c > '9') return; today = today * 10 + (c - '0'); }
  if (today == en_day && !isnan(en_i0) && !isnan(en_g0)) return;
  if (en_day != 0 && today != en_day && !isnan(en_i0) && !isnan(en_g0)) {
    bool yest = p1DaysOf(today) - p1DaysOf(en_day) == 1;
    en_yi = yest ? imp - en_i0 : NAN;
    en_yg = yest ? p1.gas - en_g0 : NAN;
  }
  en_day = today; en_i0 = imp; en_g0 = p1.gas;
  Preferences pr;   // v1.29: eigen begin/end (de globale preferences is hier gesloten)
  if (pr.begin("sjalay-cfg", false)) {
    pr.putFloat("en_yi", en_yi); pr.putFloat("en_yg", en_yg);
    pr.putInt("en_day", en_day); pr.putFloat("en_i0", en_i0); pr.putFloat("en_g0", en_g0);
    pr.end();
  }
  Serial.printf("[P1] nieuwe dag %06ld: %.3f kWh, %.3f m3\n", (long)en_day, en_i0, en_g0);
}

// ,"ed":"jjmmdd","ei":vandaag kWh,"ey":gisteren kWh,"gi":vandaag m³,"gy":gisteren m³,"gb":gas brandt (0/1)
String p1JsonDay() {
  String o;
  bool f = p1Fresh();
  char b[24];
  o += ",\"ed\":"; if (en_day) { snprintf(b, sizeof(b), "\"%06ld\"", (long)en_day); o += b; } else o += "null";
  float imp = p1.it1 + p1.it2;
  o += ",\"ei\":"; if (f && !isnan(imp) && !isnan(en_i0)) { snprintf(b, sizeof(b), "%.2f", imp - en_i0); o += b; } else o += "null";
  o += ",\"ey\":"; if (!isnan(en_yi)) { snprintf(b, sizeof(b), "%.2f", en_yi); o += b; } else o += "null";
  o += ",\"gi\":"; if (f && !isnan(p1.gas) && !isnan(en_g0)) { snprintf(b, sizeof(b), "%.3f", p1.gas - en_g0); o += b; } else o += "null";
  o += ",\"gy\":"; if (!isnan(en_yg)) { snprintf(b, sizeof(b), "%.3f", en_yg); o += b; } else o += "null";
  bool burn = f && gas_burn && gas_upd_ms && millis() - gas_upd_ms < 8UL * 60000UL;   // geen nieuwe stand in 8 min: niet meer "brandt"
  o += ",\"gb\":"; o += burn ? "1" : "0";
  return o;
}

static bool p1Fresh() { return p1_status != 2 && p1_last_ok != 0 && millis() - p1_last_ok < P1_STALE_MS; }

// ,"key":waarde  of  ,"key":null (geen of te oude waarde)
static void jAdd(String &o, const char *key, float v, uint8_t dec) {
  o += ",\""; o += key; o += "\":";
  if (!p1Fresh() || isnan(v)) { o += "null"; return; }
  char b[24]; snprintf(b, sizeof(b), "%.*f", dec, v); o += b;
}

// v1.22: in twee delen voor de groepsvolgorde van de Sheet: energie (essentie) en P1-details
// Energie: vermogen, kwartier, maandpiek, afname/injectie dag-nacht, gas (water wb/wc volgt later)
String p1JsonMain() {
  String o;
  o.reserve(200);
  jAdd(o, "pb", p1.w, 0);    jAdd(o, "pk", p1.avg, 0);  jAdd(o, "pl", p1.peak, 0);
  jAdd(o, "pf", p1.it1, 3);  jAdd(o, "pg", p1.it2, 3);  jAdd(o, "ph", p1.et1, 3); jAdd(o, "pi", p1.et2, 3);
  jAdd(o, "ps", p1.gas, 3);
  return o;
}
// P1-details: status, tarief, fasen, spanning, stroom, stroomuitval, gas tijd, water status, dongle Wi-Fi
String p1JsonDetail() {
  String o;
  o.reserve(260);
  uint8_t st = p1_status;
  if (st == 0 && !p1Fresh()) st = 1;                      // te lang geen geslaagde lezing
  o += ",\"pa\":"; o += st;
  jAdd(o, "pj", p1.tariff, 0);
  jAdd(o, "pc", p1.w1, 0);  jAdd(o, "pd", p1.w2, 0);  jAdd(o, "pe", p1.w3, 0);
  jAdd(o, "pm", p1.u1, 1);  jAdd(o, "pn", p1.u2, 1);  jAdd(o, "po", p1.u3, 1);
  jAdd(o, "pp", p1.i1, 2);  jAdd(o, "pq", p1.i2, 2);  jAdd(o, "pr", p1.i3, 2);
  jAdd(o, "pu", p1.pfail, 0);
  o += ",\"pt\":";
  if (p1Fresh() && p1.gas_ts[0]) { o += "\""; o += p1.gas_ts; o += "\""; } else o += "null";
  o += ",\"wa\":2";                                     // watermeter: nog niet ingesteld
  jAdd(o, "pv", p1.wifi, 0);
  return o;
}

String getJSON() {
  unsigned long upt = (millis() - boot_millis) / 1000;
  // v1.4: ruwe DHT22-waarden e/f zijn "null" zolang de laatste lezing mislukte (geen 0 meer)
  char e_s[12], f_s[12];
  if (dht_ok) { snprintf(e_s, sizeof(e_s), "%.1f", temp_dht); snprintf(f_s, sizeof(f_s), "%.1f", humi); }
  else { strlcpy(e_s, "null", sizeof(e_s)); strlcpy(f_s, "null", sizeof(f_s)); }
  char E_s[12], F_s[12], G_s[12];
  dsRoleJson(E_s, sizeof(E_s), ds_cellar);
  dsRoleJson(F_s, sizeof(F_s), ds_pump);
  dsRoleJson(G_s, sizeof(G_s), ds_return);
  bool dew_alert = effective_setpoint > (float)heating_setpoint + 0.01f;  // dauwpuntcorrectie actief?
  bool nacht = light_ldr < LDR_DARK_THRESHOLD;
  char pon[MAX_PIXELS + 1];
  for (int i = 0; i < pixels_num && i < MAX_PIXELS; i++) pon[i] = pixel_on[i] ? '1' : '0';
  pon[pixels_num < MAX_PIXELS ? pixels_num : MAX_PIXELS] = '\0';
  char pixAan[MAX_PIXELS + 3];
  snprintf(pixAan, sizeof(pixAan), "P=%s", pon);  // "P="-prefix: appendRow() in Sheets bewaart zo leidende nullen
  // v1.18: met Proliphix is "d" (kamertemp van de regeling) de Proliphix-temperatuur, null als onbekend
  char d_s[12];
  if (plxActive()) {
    if (plxFresh() && !isnan(plx_t)) snprintf(d_s, sizeof(d_s), "%.1f", plx_t);
    else strlcpy(d_s, "null", sizeof(d_s));
  } else snprintf(d_s, sizeof(d_s), "%.1f", room_temp);
  // v1.22: opbouw per groep, in dezelfde volgorde als de Sheet (Apps Script v1.9). Sleutels ongewijzigd.
  char dsk_s[12];
  dsRoleJson(dsk_s, sizeof(dsk_s), ds_primary);
  char b[128];
  String out;
  out.reserve(1100);
  // 1. basis
  snprintf(b, sizeof(b), "{\"room\":\"%s\"", room_id); out += b;
  // 2. verwarming living: kamer, kamer DS (enkel met Proliphix), set, HEAT, CV-aanvoer, branduren, dew alert
  out += ",\"d\":"; out += d_s;
  if (plxActive()) { out += ",\"dsk\":"; out += dsk_s; }
  snprintf(b, sizeof(b), ",\"y\":%.1f,\"c\":%d,\"b\":%d,\"F\":%s",
    effective_setpoint, heating_setpoint, heating_on ? 1 : 0, F_s); out += b;
  // v1.19: branduren (min): met Proliphix zijn teller, anders de eigen teller (relais 1 of 2)
  out += ",\"bu\":";
  if (plxActive()) { if (plx_det_at && plx_usage >= 0) out += plx_usage; else out += "null"; }
  else if (feat_heat || feat_sww) out += (unsigned long)(burn_sec / 60UL);
  else out += "null";
  snprintf(b, sizeof(b), ",\"h\":%d", dew_alert ? 1 : 0); out += b;
  out += plxJsonPart();
  // 3. andere temperaturen en klimaat: kelder, DHT22, vocht, dauwpunt
  snprintf(b, sizeof(b), ",\"E\":%s,\"e\":%s,\"f\":%s", E_s, e_s, f_s); out += b;
  if (dew_valid) { snprintf(b, sizeof(b), ",\"g\":%.1f", dew); out += b; } else out += ",\"g\":null";   // v1.24
  // 4. sanitair warm water: boiler, SWW set, SWW pomp, SWW-aanvoer
  snprintf(b, sizeof(b), ",\"k\":%.1f,\"j\":%d,\"i\":%d,\"G\":%s", temp_boiler, boiler_setpoint, sww_on ? 1 : 0, G_s); out += b;
  // 5. energie (P1)
  out += p1JsonMain();
  // 6. verlichting en aanwezigheid
  if (lampAnyShelly()) {   // v1.21: verbruik lampen (Shelly's)
    float pw = 0, wh = 0; bool any = false;
    for (int i = 0; i < pixels_num; i++) { float w = lampW(i); if (!isnan(w)) { pw += w; any = true; } wh += lamp_wh[i]; }
    if (any) snprintf(b, sizeof(b), ",\"pw\":%.0f,\"kwh\":%.3f", pw, wh / 1000.0f);
    else     snprintf(b, sizeof(b), ",\"pw\":null,\"kwh\":%.3f", wh / 1000.0f);
    out += b;
  }
  snprintf(b, sizeof(b), ",\"l\":%d,\"m\":%d,\"t\":%d,\"n\":%d,\"s\":%d,\"r\":\"%s\"",
    light_ldr, nacht ? 1 : 0, mov1_triggers, bed ? 1 : 0, pixel0_mode, pixAan); out += b;
  snprintf(b, sizeof(b), ",\"o\":%d,\"p\":%d,\"q\":%d", (int)neo_r, (int)neo_g, (int)neo_b); out += b;
  // 7. P1-details
  out += p1JsonDetail();
  if (p1_ip[0]) out += p1JsonDay();   // v1.25: verbruik per dag (landingspagina; niet in de Sheet)
  // 8. diagnose (zonder "x" sinds v1.22)
  snprintf(b, sizeof(b), ",\"a\":%lu,\"J\":%d,\"K\":%d", upt, feat_heat ? 1 : 0, feat_sww ? 1 : 0); out += b;
  snprintf(b, sizeof(b), ",\"u\":%d,\"v\":%u,\"w\":%u,\"z\":\"%s\"",
    ap_mode_active ? 0 : WiFi.RSSI(), (unsigned)(ESP.getFreeHeap()/1024), (unsigned)(ESP.getMaxAllocHeap()/1024), reset_reason_txt); out += b;
  snprintf(b, sizeof(b), ",\"A\":%u,\"D\":%u,\"B\":%u,\"C\":%u}",
    (unsigned)boot_count, (unsigned)sheets_fail_total, (unsigned)dht_fail_streak, (unsigned)dht_fail_total); out += b;
  return out;
}

// mDNS-hostnamen mogen enkel a-z/0-9/streepjes bevatten (RFC-conform, en wat ESPmDNS
// effectief accepteert): kleine letters forceren, ongeldige tekens weggooien, geen leidend/
// sluitend streepje, "sjalay" als terugval bij een lege of volledig ongeldige invoer.
void sanitizeMdnsName(String &v) {
  v.trim();
  v.toLowerCase();
  String out = "";
  for (size_t i = 0; i < v.length() && out.length() < 31; i++) {
    char c = v[i];
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-') out += c;
  }
  while (out.length() > 0 && out[0] == '-') out.remove(0, 1);
  while (out.length() > 0 && out[out.length() - 1] == '-') out.remove(out.length() - 1, 1);
  if (out.length() == 0) out = "sjalay";
  v = out;
}

// ============== NVS: LADEN / OPSLAAN ==============
void loadConfigFromNVS() {
  { String t = preferences.getString(NVS_ROOM_ID, "Sjalay"); strlcpy(room_id, t.c_str(), sizeof(room_id)); }
  { String t = preferences.getString(NVS_WIFI_SSID, "netwerknaam"); strlcpy(wifi_ssid, t.c_str(), sizeof(wifi_ssid)); }
  { String t = preferences.getString(NVS_WIFI_PASS, "paswoord"); strlcpy(wifi_pass, t.c_str(), sizeof(wifi_pass)); }
  { String t = preferences.getString(NVS_STATIC_IP, "192.168.xx.xx"); strlcpy(static_ip_str, t.c_str(), sizeof(static_ip_str)); }
  { String t = preferences.getString("mdns_name", "sjalay"); strlcpy(mdns_name, t.c_str(), sizeof(mdns_name)); }
  heating_auto     = preferences.getBool("heat_auto", false);
  relay_manual     = preferences.getBool("relay_man", false);
  heat_min         = constrain(preferences.getInt("heat_min", 5), 2, 25);     // v1.8
  sww_min          = constrain(preferences.getInt("sww_min", 10), 3, 50);     // v1.8
  heating_setpoint = constrain(preferences.getInt("heat_sp", 20), heat_min, 30);
  dew_margin       = constrain(preferences.getFloat("dew_margin", 2.0), -10.0f, 10.0f);
  dew_enabled      = preferences.getBool("dew_en", true);   // v1.5
  hyst_cv          = constrain(preferences.getFloat("hyst_cv", 1.0), 0.2f, 5.0f);
  // v1.7: nieuwe schaal (0 = donker). Oude sleutel "ldr_dark" (100 = donker) eenmalig omrekenen.
  if (preferences.isKey("ldr_dk2"))        LDR_DARK_THRESHOLD = constrain(preferences.getInt("ldr_dk2", 60), 0, 100);
  else if (preferences.isKey("ldr_dark"))  LDR_DARK_THRESHOLD = constrain(100 - preferences.getInt("ldr_dark", 40), 0, 100);
  else                                     LDR_DARK_THRESHOLD = 60;
  { String t = preferences.getString("gas_url", ""); strlcpy(gas_url, t.c_str(), sizeof(gas_url)); }
  sheets_interval_min = constrain(preferences.getInt("sheets_min", 5), 1, 60);

  sww_auto        = preferences.getBool("sww_auto", false);
  relay2_manual   = preferences.getBool("relay2_man", false);
  boiler_setpoint = constrain(preferences.getInt("boiler_sp", 40), sww_min, 60);
  hyst_sww        = constrain(preferences.getFloat("hyst_sww", 5.0), 0.5f, 15.0f);
  feat_heat       = preferences.getBool("f_heat", true);   // v1.12
  feat_sww        = preferences.getBool("f_sww", true);    // v1.12
  { String t = preferences.getString("p1_ip", ""); strlcpy(p1_ip, t.c_str(), sizeof(p1_ip)); }   // v1.14
  en_day = preferences.getInt("en_day", 0);   // v1.25
  en_i0 = preferences.getFloat("en_i0", NAN); en_g0 = preferences.getFloat("en_g0", NAN);
  en_yi = preferences.getFloat("en_yi", NAN); en_yg = preferences.getFloat("en_yg", NAN);
  { String t = preferences.getString("au_user", ""); strlcpy(auth_user, t.c_str(), sizeof(auth_user)); }   // v1.15
  { String t = preferences.getString("au_pass", ""); strlcpy(auth_pass, t.c_str(), sizeof(auth_pass)); }
  auth_ext_open = preferences.getBool("au_ext", false);
  heat_via = constrain(preferences.getInt("heat_via", 0), 0, 1);   // v1.18
  burn_sec = preferences.getUInt("bu_sec", 0); burn_saved = burn_sec;   // v1.19
  burn_reset_t = preferences.getLong("bu_rst", 0);
  if (preferences.getBytesLength("lw_px") == sizeof(lamp_wh)) preferences.getBytes("lw_px", lamp_wh, sizeof(lamp_wh));   // v1.21
  { float sum = 0; for (int i = 0; i < MAX_PIXELS; i++) sum += lamp_wh[i]; lamp_saved_sum = sum; }
  lamp_reset_t = preferences.getLong("lw_rst", 0);
  for (int i = 0; i < MAX_PIXELS; i++) for (int j = 0; j < MAX_SHELLY_PER_PIXEL; j++) { sh_w[i][j] = NAN; sh_last_wh[i][j] = -1; }
  { String t = preferences.getString("plx_ip", ""); strlcpy(plx_ip, t.c_str(), sizeof(plx_ip)); }
  { String t = preferences.getString("plx_user", "admin"); strlcpy(plx_user, t.c_str(), sizeof(plx_user)); }
  { String t = preferences.getString("plx_pass", ""); strlcpy(plx_pass, t.c_str(), sizeof(plx_pass)); }
  plx_rb_count = preferences.getUInt("plx_rb", 0);   // v1.24
  plx_rb_last  = preferences.getLong("plx_rbt", 0);
  plx_rb_since = preferences.getLong("plx_rbs", 0);
}

void loadPixelConfigFromNVS() {
  preferences.begin("sjalay-cfg", true);
  neo_r = preferences.getUChar("neo_r", 255);
  neo_g = preferences.getUChar("neo_g", 255);
  neo_b = preferences.getUChar("neo_b", 255);
  pixels_num = constrain(preferences.getInt("pixels_num", 8), 1, MAX_PIXELS);
  fade_duration = constrain(preferences.getInt("fade_duration", 2), 1, 10);
  light_on_min = constrain(preferences.getInt("light_on_min", 0), 0, 30);
  pixel0_mode = preferences.getInt("pixel_mode_0", 0);
  pixel0_manual_on = preferences.getBool("pixel0_man_on", false);
  bed = preferences.getBool("bed_state", false);
  for (int i = 0; i < pixels_num; i++) {
    char nkey[24]; snprintf(nkey, sizeof(nkey), "pixel_nick_%d", i);
    char defnick[32]; snprintf(defnick, sizeof(defnick), "%s Pixel %d", room_id, i);
    String tmp = preferences.getString(nkey, defnick);
    strlcpy(pixel_nicknames[i], tmp.c_str(), sizeof(pixel_nicknames[i]));
    char okey[24]; snprintf(okey, sizeof(okey), "pixel_on_%d", i);
    pixel_on[i] = preferences.getBool(okey, false);
    prev_pixel_on[i] = pixel_on[i];
    char skey[16]; snprintf(skey, sizeof(skey), "shelly_%d", i);
    String stmp = preferences.getString(skey, "");
    strlcpy(shelly_cfg[i], stmp.c_str(), sizeof(shelly_cfg[i]));
    char fkey[16]; snprintf(fkey, sizeof(fkey), "poff_%d", i);   // v1.30
    pixel_off_min[i] = constrain(preferences.getInt(fkey, 0), 0, PIXEL_OFF_MAX);
  }
  preferences.end();
  updateFadeInterval();
  parseAllShellyConfig();
}

void factoryResetAndReboot() {
  preferences.begin("sjalay-cfg", false);
  preferences.clear();
  preferences.end();
  delay(300);
  ESP.restart();
}

// ============== WEB-UI: LANDINGSPAGINA (eenvoudige weergave voor huurders/gasten) ==============
// Bewust minimalistisch: enkel de knoppen die een gast echt nodig heeft (licht aan/uit +
// kleur, verwarmings-/SWW-setpoint), geen tekstlabels waar een icoon/kleur volstaat, geen
// Auto/Handmatig-schakelaars of los relais. Bij elke keer laden wordt BEIDE regelkringen
// geforceerd naar Auto gezet (veiligheid: een gast mag nooit per ongeluk in Handmatig
// vastzitten) - NVS wordt enkel beschreven bij een effectieve wissel, niet bij elke reload.
void handleLanding(AsyncWebServerRequest *request) {
  bool nvs_dirty = false;
  preferences.begin("sjalay-cfg", false);
  if (!heating_auto) { heating_auto = true; preferences.putBool("heat_auto", true); nvs_dirty = true; }
  if (!sww_auto)     { sww_auto     = true; preferences.putBool("sww_auto", true);  nvs_dirty = true; }
  preferences.end();
  if (nvs_dirty) { updateHeatingLogic(); updateSWWLogic(); }

  AsyncResponseStream *p = request->beginResponseStream("text/html; charset=utf-8");
  p->print("<!DOCTYPE html><html><head><meta charset='utf-8'>"
            "<meta name='viewport' content='width=device-width, initial-scale=1'>"
            "<title>");
  p->print(room_id);
  p->print("</title><style>"
    "*{box-sizing:border-box;}"
    "body{font-family:Arial,sans-serif;background:#f2f2f2;margin:0;padding:0;color:#222;}"
    ".hdr{background:#ffcc00;padding:18px 10px;text-align:center;font-size:24px;font-weight:bold;}"
    ".wrap{max-width:480px;margin:0 auto;padding:16px;}"
    ".sec{font-size:12px;color:#999;text-transform:uppercase;letter-spacing:1px;margin:22px 4px 8px;}"
    ".lights{display:grid;grid-template-columns:repeat(auto-fill,minmax(90px,1fr));gap:12px;margin-top:6px;}"
    ".ltile{aspect-ratio:1/1;border-radius:16px;border:none;background:#fff;box-shadow:0 1px 3px rgba(0,0,0,.15);"
    "display:flex;flex-direction:column;align-items:center;justify-content:center;cursor:pointer;padding:6px;"
    "transition:background .2s;}"
    ".ltile .ic{font-size:30px;filter:grayscale(1) opacity(.45);}"
    ".ltile.on .ic{filter:none;}"
    ".ltile .nm{font-size:11px;margin-top:4px;color:#555;text-align:center;line-height:1.2;}"
    ".ltile.on .nm{color:#fff;text-shadow:0 1px 2px rgba(0,0,0,.4);}"
    ".ltile.locked{opacity:.55;cursor:default;}"
    ".colorwrap{display:flex;align-items:center;justify-content:center;gap:14px;margin-top:10px;}"
    ".colorwrap input[type=color]{width:52px;height:52px;border:none;border-radius:50%;padding:0;cursor:pointer;background:none;}"
    ".bedbtn{width:52px;height:52px;border-radius:50%;border:2px solid #ccc;background:#fff;"
    "font-size:26px;line-height:1;cursor:pointer;display:flex;align-items:center;justify-content:center;padding:0;}"
    ".bedbtn.on{background:#2c3968;border-color:#2c3968;}"
    ".p0btn{width:52px;height:52px;border-radius:50%;border:2px solid #ccc;background:#fff;"
    "font-size:26px;line-height:1;cursor:pointer;display:flex;align-items:center;justify-content:center;padding:0;}"
    ".p0btn.on{background:#1b7a43;border-color:#1b7a43;}"
    ".card{background:#fff;border-radius:16px;box-shadow:0 1px 3px rgba(0,0,0,.15);padding:18px;text-align:center;margin-bottom:16px;}"
    ".icring{width:58px;height:58px;border-radius:50%;display:inline-flex;align-items:center;justify-content:center;"
    "font-size:30px;background:#fff;border:3px solid #fff;box-shadow:0 1px 3px rgba(0,0,0,.2);transition:background .2s,border-color .2s;}"
    ".icring.active{background:#ffe3e3;border-color:#e03131;}"
    ".card .big{font-size:40px;font-weight:bold;margin:10px 0 14px;}"
    ".card .big .soll{font-size:20px;font-weight:normal;}"
    ".card.heat .big{color:#e05c00;}"
    ".card.sww .big{color:#0077cc;}"
    "input[type=range]{width:90%;height:34px;}"
    ".gearwrap{text-align:center;margin:28px 0 10px;}"
    // v1.25: energiekaart (taalloos): kolommen datum | stroom | gas
    ".egrid{display:grid;grid-template-columns:auto 1fr 1fr;align-items:center;row-gap:6px;column-gap:8px;}"
    ".egrid .dt{font-size:12px;color:#999;text-align:left;}"
    ".egrid .tv{font-size:16px;font-weight:bold;color:#333;}"
    ".egrid .yv{font-size:14px;color:#999;}"
    ".egrid .pw{font-size:30px;font-weight:bold;}"
    ".icring.off{filter:grayscale(1) opacity(.45);}"
    ".plxl{margin:-6px 0 12px;text-align:center;font-size:17px;color:#e05c00;}"   // v1.26: in de verwarmingskaart
    ".plxl button{margin-left:8px;border:1px solid #ccc;background:#fff;border-radius:14px;padding:3px 12px;font-size:17px;cursor:pointer;}"
    ".gearwrap a{font-size:26px;text-decoration:none;opacity:.5;}"
    "</style></head><body>");

  p->print("<div class=\"hdr\">");
  p->print(room_id);
  p->print("</div><div class=\"wrap\">");

  // ---- Lichten ----
  p->print("<div class=\"lights\" id=\"lights\">");
  char hexcol[8]; snprintf(hexcol, sizeof(hexcol), "#%02x%02x%02x", neo_r, neo_g, neo_b);
  for (int i = 0; i < pixels_num; i++) {
    // Pixel 0 tijdens Bed-modus: "vergrendeld" getoond (maan-icoon, gedimd, geen tik-
    // actie) i.p.v. een normale tegel die toch genegeerd wordt door de bestaande
    // bed-logica in updatePixelLogic() - anders lijkt een tik ten onrechte niets te doen.
    bool locked = (i == 0 && bed);
    p->printf("<button type=\"button\" class=\"ltile%s%s\" id=\"lt-%d\" data-idx=\"%d\" style=\"background:%s\" "
      "onclick=\"toggleLight(%d)\"><span class=\"ic\">%s</span><span class=\"nm\">%s</span></button>",
      (!locked && pixel_on[i]) ? " on" : "", locked ? " locked" : "", i, i,
      (!locked && pixel_on[i]) ? hexcol : "#fff", i,
      locked ? "&#127769;" : "&#128161;", pixel_nicknames[i]);
  }
  p->print("</div>");
  // Bed-modus (nachtmodus): zelfde grootte als de kleurkiezer, links ernaast. Herbruikt de
  // bestaande bed-variabele/NVS-veld en het /toggle_bed-endpoint (al aanwezig sinds v0.9,
  // voorheen enkel op /advanced) - hier enkel een knop toegevoegd, geen nieuwe backend-logica.
  // Pixel-0-modusknop (AUTO/MANUEEL), zelfde vorm/grootte als de bed-knop, ernaast geplaatst.
  // Hergebruikt het bestaande /toggle_pixel_mode-endpoint (al aanwezig sinds v0.2) - dit is
  // enkel de ontbrekende weg terug naar AUTO vanaf de landingspagina (zie v0.16-changelog).
  p->printf("<div class=\"colorwrap\">"
    "<button type=\"button\" id=\"bedToggle\" class=\"bedbtn%s\" onclick=\"toggleBed()\">&#128719;</button>"
    "<button type=\"button\" id=\"p0modeToggle\" class=\"p0btn%s\" onclick=\"toggleP0Mode()\">%s</button>"
    "<input type=\"color\" id=\"colorPicker\" value=\"%s\" onchange=\"setNeoColor(this.value)\">"
    "</div>", bed ? " on" : "", pixel0_mode == 1 ? " on" : "",
    pixel0_mode == 1 ? "&#9995;" : "&#128260;", hexcol);

  // ---- Verwarming ----
  // IST (huidige, gemeten temperatuur) en SOLL (effectieve/gevraagde doeltemp, incl.
  // dauwpuntcorrectie) samen op één lijn, in de kaartkleur: groot IST eerst, dan kleiner
  // "(-> X°)" tussen haakjes met spatie ervoor - live bijgewerkt tijdens het schuiven en
  // nadien gesynchroniseerd met de echte effectieve setpoint via /json.
  p->printf("<div class=\"card heat\"%s><div class=\"icring%s\" id=\"ic-heat\">&#128293;</div>"
    "<div class=\"big\"><span id=\"v-rt\">%s</span><span class=\"soll\" id=\"v-heff-t\"> (&rarr; %d&deg;)</span></div>",
    feat_heat ? "" : " style=\"display:none\"",   // v1.12
    heating_on ? " active" : "",
    plxActive() ? ((plxFresh() && !isnan(plx_t)) ? degComma(plx_t).c_str() : "n.v.t.")
                : (room_temp_reliable ? degComma(room_temp).c_str() : "n.v.t."),
    (int)round(effective_setpoint));
  // v1.18: Proliphix: statusregel + "terug naar schema" (knop enkel zichtbaar bij een aanpassing)
  // v1.26: binnen de verwarmingskaart, tussen de temperatuur en de schuif
  if (plxActive()) {
    // v1.25: taalloze schemaregel (huidig blok + setpoint, volgend blok + begintijd + setpoint), ingevuld door refresh()
    p->printf("<div id=\"plx-box\" class=\"plxl\"><span id=\"v-plx\">&hellip;</span>"
      "<button type=\"button\" id=\"b-plx\" title=\"schema\" onclick=\"fetch('/plx_schedule').then(function(){setTimeout(refresh,2500);})\" "
      "style=\"display:%s;\">&#8617;</button></div>",
      (plxFresh() && plx_sbst == 3) ? "inline-block" : "none");   // v1.18d: bij hold geen knop voor huurders
  }
  p->printf("<form action=\"/set_setpoint\" method=\"get\" onsubmit=\"event.preventDefault();\">"
    "<input type=\"range\" id=\"sl-hsp\" min=\"%d\" max=\"30\" value=\"%d\" "
    "oninput=\"document.getElementById('v-heff-t').textContent=' (\xe2\x86\x92 '+this.value+'\xc2\xb0)'\" "
    "onchange=\"setVal('/set_setpoint',this.value)\"></form></div>", heat_min, heating_setpoint);

  // ---- SWW ----
  // Idem: groot IST (gemeten boilertemp), klein "(-> X°)" = SOLL (setpoint; voor SWW
  // momenteel gelijk aan de effectieve doeltemp, geen aparte correctie zoals bij verwarming).
  p->printf("<div class=\"card sww\"%s><div class=\"icring%s\" id=\"ic-sww\">&#128703;</div>"
    "<div class=\"big\"><span id=\"v-bt\">%s</span><span class=\"soll\" id=\"v-bsp-t\"> (&rarr; %d&deg;)</span></div>"
    "<form action=\"/set_boiler_setpoint\" method=\"get\" onsubmit=\"event.preventDefault();\">"
    "<input type=\"range\" id=\"sl-bsp\" min=\"%d\" max=\"60\" value=\"%d\" "
    "oninput=\"document.getElementById('v-bsp-t').textContent=' (\xe2\x86\x92 '+this.value+'\xc2\xb0)'\" "
    "onchange=\"setVal('/set_boiler_setpoint',this.value)\"></form></div>",
    feat_sww ? "" : " style=\"display:none\"",   // v1.12
    sww_on ? " active" : "",
    boiler_temp_reliable ? degComma(temp_boiler).c_str() : "n.v.t.",
    boiler_setpoint, sww_min, boiler_setpoint);

  // v1.14: energiekaart (enkel met P1-meter)
  if (p1_ip[0]) {
    // v1.25: taalloos: stroom (vermogen in kleur) en gas (vlam in kleur als het brandt), vandaag en gisteren
    p->print("<div class=\"card p1\"><div class=\"egrid\">"
      "<span></span><span><span class=\"icring\" id=\"ic-p1\">&#9889;</span></span>"
      "<span><span class=\"icring off\" id=\"ic-gas\">&#128293;</span></span>"
      "<span></span><span class=\"pw\" id=\"v-p1w-l\">&hellip;</span><span></span>"
      "<span class=\"dt\" id=\"v-d0\"></span><span class=\"tv\" id=\"v-ei\"></span><span class=\"tv\" id=\"v-gi\"></span>"
      "<span class=\"dt\" id=\"v-d1\"></span><span class=\"yv\" id=\"v-ey\"></span><span class=\"yv\" id=\"v-gy\"></span>"
      "</div></div>");
  }

  // ---- Geavanceerd (enkel icoon, geen tekst) ----
  p->print("<div class=\"gearwrap\"><a href=\"/advanced\">&#9881;&#65039;</a></div>");

  p->printf("<script>"
    "var pixelsNum=%d;"
    "function toHex(v){return ('0'+Math.round(v).toString(16)).slice(-2);}"
    "var lastHex='#ffffff';"
    "var bedOn=false;",
    pixels_num);
  p->print(
    "function setVal(url,v){fetch(url+'?value='+v).then(refresh);}"
    "function toggleLight(i){if(i==0&&bedOn)return;fetch('/toggle_pixel?idx='+i).then(refresh);}"
    "function toggleBed(){fetch('/toggle_bed').then(refresh);}"
    "function toggleP0Mode(){fetch('/toggle_pixel_mode').then(refresh);}"
    "function setNeoColor(hex){"
      "var r=parseInt(hex.slice(1,3),16),g=parseInt(hex.slice(3,5),16),b=parseInt(hex.slice(5,7),16);"
      "lastHex=hex;"
      "fetch('/setcolor?r='+r+'&g='+g+'&b='+b).then(refresh);}"
    "function refresh(){"
      "fetch('/json?'+Date.now(),{cache:'no-store'}).then(r=>r.json()).then(data=>{"
        "lastHex='#'+toHex(data.o)+toHex(data.p)+toHex(data.q);"
        "if(document.activeElement.id!=='colorPicker')document.getElementById('colorPicker').value=lastHex;"
        "bedOn=!!data.n;"
        "var bb=document.getElementById('bedToggle');if(bb)bb.className='bedbtn'+(bedOn?' on':'');"
        "var pb=document.getElementById('p0modeToggle');if(pb){pb.className='p0btn'+(data.s===1?' on':'');pb.innerHTML=(data.s===1?'&#9995;':'&#128260;');}"
        "var ponBits=(data.r||'P=').slice(2);"
        "for(var i=0;i<pixelsNum;i++){"
          "var t=document.getElementById('lt-'+i);if(!t)continue;"
          "var locked=(i==0&&bedOn);"
          "var on=!locked&&ponBits.charAt(i)==='1';"
          "t.className='ltile'+(on?' on':'')+(locked?' locked':'');"
          "t.style.background=on?lastHex:'#fff';"
          "if(i==0){var ic=t.querySelector('.ic');if(ic)ic.innerHTML=locked?'&#127769;':'&#128161;';}"
        "}"
        "var vr=document.getElementById('v-rt');if(vr)vr.textContent=(data.d==null)?'n.v.t.':data.d.toFixed(1).replace('.',',')+'°';"
        // v1.25: schemaregel met symbolen: 1 ochtend, 2 dag, 3 avond, 4 nacht, 5 hold, 6 aangepast
        "var vp=document.getElementById('v-plx');if(vp){var PI=['','\u{1F305}','\u2600\uFE0F','\u{1F306}','\u{1F319}','\u{1F512}','\u270B'];"
          "var dg=function(v){return (Math.round(v*10)%10?v.toFixed(1).replace('.',','):Math.round(v))+'\u00B0';};"
          "var tx;if(!data.plx_ok)tx='\u26A0\uFE0F';else if(data.plx_md===1)tx='\u26D4';"
          "else{tx=(PI[data.plx_st===3?6:data.plx_st===2?5:data.plx_pr]||'')+' '+(data.plx_sp!=null?dg(data.plx_sp):'');"
          "if(data.plx_np>0){var h=Math.floor(data.plx_nt/60),mi=data.plx_nt%60;"
          "tx+='\u2003\u23ED '+h+':'+(mi<10?'0':'')+mi+' '+PI[data.plx_np]+' '+dg(data.plx_ns);}}"
          "vp.textContent=tx;}"
        "var bp=document.getElementById('b-plx');if(bp)bp.style.display=(data.plx_ok&&data.plx_st==3)?'inline-block':'none';"
        "var ht=document.getElementById('v-heff-t');if(ht&&document.activeElement.id!=='sl-hsp')ht.textContent=' (→ '+Math.round(data.y)+'°)';"
        "var hs=document.getElementById('sl-hsp');if(hs&&document.activeElement.id!=='sl-hsp')hs.value=data.c;"
        "var ih=document.getElementById('ic-heat');if(ih)ih.className='icring'+(data.b?' active':'');"
        "var vb=document.getElementById('v-bt');if(vb)vb.textContent=data.k.toFixed(1).replace('.',',')+'°';"
        // v1.14: energiekaart
        // v1.25: vermogen in kleur (groen < 500 W, oranje < 2000 W, rood), vandaag/gisteren met datum
        "var pw=document.getElementById('v-p1w-l');if(pw){var col=(data.pb==null)?'#999':data.pb<500?'#2a9d2a':data.pb<2000?'#e08a00':'#d02020';"
          "pw.textContent=(data.pb==null)?'\u2013':Math.round(data.pb)+' W';pw.style.color=col;"
          "var ip=document.getElementById('ic-p1');if(ip)ip.style.borderColor=col;}"
        "var ig=document.getElementById('ic-gas');if(ig)ig.className='icring'+(data.gb?' active':' off');"
        "var nf=function(v,d,u){return (v==null)?'\u2013':v.toLocaleString('nl-BE',{minimumFractionDigits:d,maximumFractionDigits:d})+' '+u;};"
        "var st=function(id,t){var e=document.getElementById(id);if(e)e.textContent=t;};"
        "if(data.ed){var y=2000+parseInt(data.ed.substr(0,2)),mo=parseInt(data.ed.substr(2,2)),da=parseInt(data.ed.substr(4,2));"
          "var p2=function(n){return (n<10?'0':'')+n;},yd=new Date(y,mo-1,da-1);"
          "st('v-d0',p2(da)+'/'+p2(mo));st('v-d1',p2(yd.getDate())+'/'+p2(yd.getMonth()+1));}"
        "if(data.ed!==undefined){st('v-ei',nf(data.ei,1,'kWh'));st('v-ey',nf(data.ey,1,'kWh'));"
          "st('v-gi',nf(data.gi,2,'m\u00B3'));st('v-gy',nf(data.gy,2,'m\u00B3'));}"
        "var bt=document.getElementById('v-bsp-t');if(bt&&document.activeElement.id!=='sl-bsp')bt.textContent=' (→ '+data.j+'°)';"
        "var bs=document.getElementById('sl-bsp');if(bs&&document.activeElement.id!=='sl-bsp')bs.value=data.j;"
        "var is=document.getElementById('ic-sww');if(is)is.className='icring'+(data.i?' active':'');"
      "}).catch(e=>console.error(e));}"
    "document.addEventListener('DOMContentLoaded',function(){refresh();setInterval(refresh,3000);});"
    "</script>");

  p->print("</div></body></html>");
  request->send(p);
}

// ============== WEB-UI: STATUS ==============
// v1.18c: blok "Proliphix-details" op /advanced
static long plxDays(int y, int m, int d);   // v1.18e: verderop gedefinieerd
static const char* plxDayclassTxt(int c) { return c == 1 ? "In" : c == 2 ? "Out" : c == 3 ? "Away" : "?"; }
static void plxTempTxt(int f10, char *b, size_t n) {
  if (f10 == -9999 || f10 < 0) strlcpy(b, "&ndash;", n); else snprintf(b, n, "%.1f &deg;C", plxF102C(f10));
}
void writePlxDetails(AsyncResponseStream *p) {
  p->print("<div class=\"group-title\">Proliphix-details</div><table>");
  if (plx_det_at == 0) {
    p->print("<tr><td class=\"label\">Details</td><td class=\"value\">nog niet gelezen</td>"
      "<td class=\"control\"><a class=\"btn\" href=\"#\" onclick=\"fetch('/plx_details');setTimeout(function(){location.reload();},4000);return false;\">Vernieuwen</a></td></tr></table>");
    return;
  }
  unsigned long age = (millis() - plx_det_at) / 1000UL;
  p->printf("<tr><td class=\"label\">Toestel<br><span style=\"font-size:11px;color:#888;\">gelezen %lu min geleden (elk uur)</span></td>"
    "<td class=\"value\">%s &middot; %s</td>"
    "<td class=\"control\"><a class=\"btn\" href=\"#\" onclick=\"fetch('/plx_details');setTimeout(function(){location.reload();},4000);return false;\">Vernieuwen</a></td></tr>",
    age / 60UL, plx_name[0] ? plx_name : "?", plx_model[0] ? plx_model : "?");
  // klok: lokale tijd van de Proliphix, nu = gelezen waarde + verstreken tijd; afwijking t.o.v. de browser in JS
  if (plx_clock > 0) {
    long now = plx_clock + (long)age;
    time_t tt = (time_t)now; struct tm tmv; gmtime_r(&tt, &tmv);
    p->printf("<tr><td class=\"label\">Klok</td><td class=\"value\">%02d/%02d/%04d %02d:%02d:%02d "
      "<span id=\"plx-clk\" data-t=\"%ld\" style=\"font-size:12px;\"></span></td>"
      "<td class=\"control\"><a class=\"btn\" href=\"#\" title=\"tijd van deze browser naar de Proliphix sturen\" onclick=\"var d=new Date();"
      "fetch('/plx_clock?t='+(Math.floor(d.getTime()/1000)-d.getTimezoneOffset()*60));setTimeout(function(){location.reload();},5000);return false;\">gelijkzetten</a></td></tr>",
      tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900, tmv.tm_hour, tmv.tm_min, tmv.tm_sec, now);
    p->print("<script>(function(){var e=document.getElementById('plx-clk');if(!e)return;"
      "var d=new Date(),loc=Math.floor(d.getTime()/1000)-d.getTimezoneOffset()*60,df=parseInt(e.dataset.t)-loc;"
      "var a=Math.abs(df),txt=a<60?a+' s':Math.round(a/60)+' min';"
      "e.textContent=a<=30?'(juist)':(df<0?'(loopt '+txt+' achter)':'(loopt '+txt+' voor)');"
      "e.style.color=a<=60?'#2a9d2a':'#c00';})();</script>");
  } else p->print("<tr><td class=\"label\">Klok</td><td class=\"value\" colspan=\"2\">&ndash;</td></tr>");
  if (plx_uptime >= 0) {
    long u = plx_uptime + (long)age;
    p->printf("<tr><td class=\"label\">Uptime<br><span style=\"font-size:11px;color:#888;\">kort = recente herstart (stroomonderbreking?)</span></td>"
      "<td class=\"value\" colspan=\"2\">%ld d %ld u %ld min</td></tr>", u / 86400L, (u % 86400L) / 3600L, (u % 3600L) / 60L);
  }
  if (plx_rb_since > 0) {   // v1.24: herstarts geteld in NVS (geen mail meer)
    time_t ts = (time_t)plx_rb_since, tl = (time_t)plx_rb_last; struct tm a, c; gmtime_r(&ts, &a); gmtime_r(&tl, &c);
    char last[32];
    if (plx_rb_count) snprintf(last, sizeof(last), ", laatste %02d/%02d %02d:%02d", c.tm_mday, c.tm_mon + 1, c.tm_hour, c.tm_min);
    else last[0] = 0;
    p->printf("<tr><td class=\"label\">Herstarts<br><span style=\"font-size:11px;color:#888;\">geteld bij de detaillezing, geen mail</span></td>"
      "<td class=\"value\" colspan=\"2\">%u sinds %02d/%02d/%04d%s</td></tr>", (unsigned)plx_rb_count, a.tm_mday, a.tm_mon + 1, a.tm_year + 1900, last);
  }
  { static const char* const MODE[] = { "?", "Off", "Heat", "Cool", "Auto" };
    static const char* const HV[]   = { "?", "opstarten", "uit", "verwarmt", "verwarmt (trap 2)", "verwarmt (trap 3)", "koelt", "koelt (trap 2)", "wacht", "relais resetten" };
    static const char* const PER[]  = { "?", "ochtend", "dag", "avond", "nacht", "hold", "override" };
    p->printf("<tr><td class=\"label\">Modus / toestand</td><td class=\"value\" colspan=\"2\"%s>%s &middot; %s &middot; ventilator %s</td></tr>",
      plx_mode == 1 ? " style=\"color:#c00;\"" : "",
      MODE[(plx_mode >= 1 && plx_mode <= 4) ? plx_mode : 0], HV[(plx_hvac >= 1 && plx_hvac <= 9) ? plx_hvac : 0],
      plx_fan == 2 ? "aan" : plx_fan == 1 ? "uit" : "?");
    p->printf("<tr><td class=\"label\">Schema</td><td class=\"value\" colspan=\"2\">%s &middot; periode %s &middot; dagtype %s</td></tr>",
      plxStatusText(), PER[(plx_period >= 1 && plx_period <= 6) ? plx_period : 0], plxDayclassTxt(plx_class));
  }
  { char a[24], b[24], c[24];
    plxTempTxt(plx_sens[0], a, sizeof(a)); plxTempTxt(plx_sens[1], b, sizeof(b)); plxTempTxt(plx_sens[2], c, sizeof(c));
    p->printf("<tr><td class=\"label\">Sensoren<br><span style=\"font-size:11px;color:#888;\">intern / extern 1 / extern 2</span></td>"
      "<td class=\"value\" colspan=\"2\">%s / %s / %s</td></tr>", a, b, c);
  }
  { static const char* const AL[] = { "?", "&#128994; geen", "&#128993; let op", "&#128308; ALARM" };
    p->printf("<tr><td class=\"label\">Alarmen<br><span style=\"font-size:11px;color:#888;\">grenzen in te stellen op de Proliphix-webpagina</span></td>"
      "<td class=\"value\">te koud: %s &middot; te warm: %s &middot; filter: %s</td>"
      "<td class=\"control\"><a class=\"btn\" href=\"#\" title=\"komt meteen terug als de oorzaak er nog is\" onclick=\"fetch('/plx_alarm_clear');setTimeout(function(){location.reload();},5000);return false;\">wissen</a></td></tr>",
      AL[(plx_alarm[0] >= 1 && plx_alarm[0] <= 3) ? plx_alarm[0] : 0],
      AL[(plx_alarm[1] >= 1 && plx_alarm[1] <= 3) ? plx_alarm[1] : 0],
      AL[(plx_alarm[2] >= 1 && plx_alarm[2] <= 3) ? plx_alarm[2] : 0]);
  }
  if (plx_usage >= 0) {
    char since[24] = "?";
    if (plx_usage_reset > 0) { time_t tt = (time_t)plx_usage_reset; struct tm tmv; gmtime_r(&tt, &tmv);
      snprintf(since, sizeof(since), "%02d/%02d/%04d", tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900); }
    p->printf("<tr><td class=\"label\">Branduren verwarming</td><td class=\"value\">%ld u %02ld min (sinds %s)</td>"
      "<td class=\"control\"><a class=\"btn\" href=\"#\" onclick=\"if(confirm('Branduren-teller van de Proliphix op 0 zetten?')){fetch('/plx_usage0');setTimeout(function(){location.reload();},5000);}return false;\">op 0</a></td></tr>",
      plx_usage / 60L, plx_usage % 60L, since);
  }
  p->print("</table>");

  // weekschema: dagtype per weekdag + per dagtype de 4 periodes (begintijd en verwarmingstemperatuur)
  static const char* const DAY[] = { "zo", "ma", "di", "wo", "do", "vr", "za" };
  p->print("<table><tr><td class=\"label\">Weekschema</td>");
  for (int d = 1; d <= 7; d++) {   // maandag eerst
    int i = d % 7;
    p->printf("<td class=\"value\" style=\"padding:6px 2px;\">%s<br><b>%s</b></td>", DAY[i], plxDayclassTxt(plx_dayclass[i]));
  }
  p->print("</tr></table><table><tr><td class=\"label\">Dagtype</td>");
  // v1.28: symbolen zoals op de landingspagina
  static const char* const PN[] = { "&#127749;<br>Ochtend", "&#9728;&#65039;<br>Dag", "&#127750;<br>Avond", "&#127769;<br>Nacht" };
  int nP = 0, nT = 0, nC = 0; float nS = 0;
  if (!(plxFresh() && plx_sbst == 2) && !plxNextPeriod(nP, nT, nS, &nC)) nP = 0;
  const char* TH = "<td class=\"value\" style=\"background:none;color:#369;font-weight:bold;\">";
  for (int q = 0; q < 4; q++) p->printf("%s%s</td>", TH, PN[q]);
  p->print("</tr>");
  for (int c = 0; c < 3; c++) {
    p->printf("<tr><td class=\"label\">%s%s</td>", plxDayclassTxt(c + 1), (plx_class == c + 1) ? " &#9664; vandaag" : "");
    for (int q = 0; q < 4; q++) {
      String tt = (plx_pheat[c][q] < 0) ? String("&ndash;") : degTxt(plxF102C(plx_pheat[c][q]));
      bool now = (plx_class == c + 1 && plx_period == q + 1);
      bool nxt = (nP && nC == c + 1 && nP == q + 1);
      const char* mark = (now && plxFresh() && plx_sbst == 3) ? " &#9995;" : (now && plxFresh() && plx_sbst == 2) ? " &#128274;" : "";
      if (plx_pstart[c][q] >= 0)
        p->printf("<td class=\"value\"%s>%s%02d:%02d<br>%s%s</td>", now ? " style=\"background:#ffe8c0;font-weight:bold;\"" : "",
          nxt ? "&#9197; " : "", plx_pstart[c][q] / 60, plx_pstart[c][q] % 60, tt.c_str(), mark);
      else p->print("<td class=\"value\">&ndash;</td>");
    }
    p->print("</tr>");
  }
  p->print("</table>");

  // v1.18e: verhuurperiodes (special days)
  p->print("<div class=\"group-title\">Verhuurperiodes (Proliphix)</div>"
    "<p style=\"font-size:12px;color:#666;margin:0 0 6px;\">Van datum tot datum een ander dagtype (bv. <b>In</b> = comfortschema). "
    "De Proliphix schakelt vanzelf, telkens bij het begin van het volgende schemablok, en daarna weer terug.</p><table>");
  if (plx_sd_at == 0) {
    p->print("<tr><td class=\"label\">Verhuurperiodes</td><td class=\"value\" colspan=\"4\">nog niet gelezen (kort na de details)</td></tr></table>");
    return;
  }
  const char* TH2 = "<td class=\"value\" style=\"background:none;color:#369;font-weight:bold;\">";
  p->printf("<tr><td class=\"label\">Vakje</td>%sVan</td>%sTot en met</td>%sDagtype</td><td></td></tr>", TH2, TH2, TH2);
  int used = 0;
  for (int i = 0; i < 20; i++) {
    int16_t *v = plx_sd[i];
    if (!(v[0] || v[1] || v[2] || v[3] || v[4])) continue;
    used++;
    char van[24], tot[24];
    if (v[1] == 0 || v[2] == 0) {
      snprintf(van, sizeof(van), "%02d/%s/%s", v[0], v[1] ? String(v[1]).c_str() : "elke", v[2] ? String(v[2]).c_str() : "elk jaar");
      snprintf(tot, sizeof(tot), "%d dagen", v[3]);
    } else {
      snprintf(van, sizeof(van), "%02d/%02d/%04d", v[0], v[1], v[2]);
      long e = plxDays(v[2], v[1], v[0]) + (v[3] > 0 ? v[3] : 1) - 1;
      time_t tt = (time_t)e * 86400L; struct tm tmv; gmtime_r(&tt, &tmv);
      snprintf(tot, sizeof(tot), "%02d/%02d/%04d (%d d)", tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900, v[3]);
    }
    p->printf("<tr><td class=\"label\">%d</td><td class=\"value\">%s</td><td class=\"value\">%s</td><td class=\"value\"><b>%s</b></td>"
      "<td class=\"control\"><a class=\"btn\" href=\"#\" onclick=\"if(confirm('Verhuurperiode %d verwijderen?')){fetch('/plx_sd_del?k=%d');setTimeout(function(){location.reload();},12000);}return false;\">verwijderen</a></td></tr>",
      i + 1, van, tot, plxDayclassTxt(v[4]), i + 1, i + 1);
  }
  if (!used) p->print("<tr><td class=\"label\">&ndash;</td><td class=\"value\" colspan=\"4\">geen verhuurperiodes</td></tr>");
  p->printf("<tr><td class=\"label\">Nieuw<br><span style=\"font-size:11px;color:#888;\">%d van 20 vakjes vrij</span></td>"
    "<td class=\"value\"><input type=\"date\" id=\"sd-d\"></td>"
    "<td class=\"value\"><input type=\"number\" id=\"sd-n\" min=\"1\" max=\"240\" value=\"7\" style=\"width:50px;\"> dagen</td>"
    "<td class=\"value\"><select id=\"sd-c\"><option value=\"1\">In</option><option value=\"2\">Out</option><option value=\"3\">Away</option></select></td>"
    "<td class=\"control\"><a class=\"btn\" href=\"#\" onclick=\"var d=document.getElementById('sd-d').value,n=document.getElementById('sd-n').value,c=document.getElementById('sd-c').value,r=document.getElementById('sd-r');"
    "if(!d){r.textContent='kies een datum';return false;}r.textContent='bezig...';"
    "fetch('/plx_sd_add?d='+d+'&n='+n+'&c='+c).then(function(x){return x.text().then(function(t){r.textContent=t;if(x.ok)setTimeout(function(){location.reload();},12000);});});return false;\">toevoegen</a></td></tr>"
    "<tr><td></td><td colspan=\"4\" id=\"sd-r\" style=\"font-size:12px;color:#c60;text-align:center;\"></td></tr></table>", 20 - used);
}

void handleStatus(AsyncWebServerRequest *request) {
  AsyncResponseStream *p = request->beginResponseStream("text/html; charset=utf-8");
  p->print("<!DOCTYPE html><html><head><meta charset='utf-8'>"
            "<meta name='viewport' content='width=device-width, initial-scale=1'>"
            "<title>");
  p->print(room_id);   // v1.14c: room-naam i.p.v. vast "Sjalay"
  p->print("</title>");
  writeSharedCSS(p);
  p->print("</head><body>");
  writeHeader(p);
  p->print("<div class=\"container\">");
  writeSidebar(p, "status");
  p->print("<div class=\"main\">");

  // v1.12: zonder verwarming enkel de metingen tonen (bedieningsrijen verborgen via HH)
  const char* HH = feat_heat ? "" : " style=\"display:none\"";
  const char* HR = (feat_heat && !plxActive()) ? "" : " style=\"display:none\"";   // v1.18: enkel bij relais 1
  // v1.18b: blok 1 = Verwarming (enkel bediening en regeling); zonder verwarming verborgen
  p->printf("<div%s><div class=\"group-title\">%s</div><table>", feat_heat ? "" : " style=\"display:none\"",
    plxActive() ? "&#128293; Verwarming (via Proliphix)" : "&#128293; Verwarming");   // v1.28
  if (plxActive()) {   // v1.18
    p->printf("<tr><td class=\"label\">Proliphix<br><span style=\"font-size:11px;color:#888;\">thermostaat regelt zelf</span></td>"
      "<td class=\"value\" id=\"v-plx\">%s</td>"
      "<td class=\"control\"><a class=\"btn\" href=\"#\" onclick=\"fetch('/plx_schedule');return false;\">terug naar schema</a> "
      "<a class=\"btn\" href=\"#\" title=\"huidig setpoint vasthouden, schema uit\" onclick=\"fetch('/plx_hold');return false;\">hold</a></td></tr>",
      plxStatusText());
    p->printf("<tr><td class=\"label\">Laatste opdracht</td><td class=\"value\" colspan=\"2\">%s</td></tr>",
      plx_last_cmd[0] ? plx_last_cmd : "nog geen");
  }
  p->printf("<tr%s><td class=\"label\">Automatische modus</td><td class=\"value\" id=\"v-hauto\">%s</td>"
    "<td class=\"control\"><form action=\"/toggle_heating_auto\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\">"
    "<label class=\"switch\"><input type=\"checkbox\" id=\"cb-hauto\"%s onchange=\"submitAjax(this.form);\">"
    "<span class=\"slider-switch\"></span></label></form></td></tr>",
    HR, heating_auto ? "AAN" : "UIT", heating_auto ? " checked" : "");

  p->printf("<tr%s><td class=\"label\">Relais (handmatig)<br><span style=\"font-size:11px;color:#888;\">genegeerd in automatisch</span></td>"
    "<td class=\"value\" id=\"v-rman\">%s</td>"
    "<td class=\"control\"><form action=\"/toggle_relay_manual\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\">"
    "<label class=\"switch\"><input type=\"checkbox\" id=\"cb-rman\"%s onchange=\"submitAjax(this.form);\">"
    "<span class=\"slider-switch\"></span></label></form></td></tr>",
    HR, relay_manual ? "AAN" : "UIT", relay_manual ? " checked" : "");

  p->printf("<tr%s><td class=\"label\">Setpoint</td><td class=\"value\" id=\"v-hsp\">%d &deg;C</td>"
    "<td class=\"control\"><form action=\"/set_setpoint\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\">"
    "<input type=\"range\" class=\"slider\" id=\"sl-hsp\" name=\"value\" min=\"%d\" max=\"30\" value=\"%d\" onchange=\"submitAjax(this.form);\">"
    "</form></td></tr>", HH, heating_setpoint, heat_min, heating_setpoint);
  { char humTxt[16];
    if (isnan(humi)) strlcpy(humTxt, "n.v.t.", sizeof(humTxt));
    else snprintf(humTxt, sizeof(humTxt), "%.0f%%", humi);
    p->printf("<tr%s><td class=\"label\">Effectieve setpoint met %% vochtigheid</td><td class=\"value\" id=\"v-heff\" colspan=\"2\">%.1f &deg;C (vocht %s)</td></tr>",
      HR, effective_setpoint, humTxt);   // v1.18: HR, geen dauwpuntcorrectie bij de Proliphix
  }
  p->printf("<tr%s><td class=\"label\">Ketelvraag</td><td class=\"value\" id=\"v-hon\" colspan=\"2\">"
    "<span class=\"dot\" style=\"background:%s\"></span> %s</td></tr>",
    HH, heating_on ? "#e05c00" : "#bbb", heating_on ? "AAN" : "UIT");
  if (!plxActive()) {   // v1.19: branduren-teller (met Proliphix: zie Proliphix-details)
    char since[24] = "onbekend";
    if (burn_reset_t > 0) { time_t tt = (time_t)burn_reset_t; struct tm tmv; gmtime_r(&tt, &tmv);
      snprintf(since, sizeof(since), "%02d/%02d/%04d", tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900); }
    p->printf("<tr><td class=\"label\">Branduren ketel<br><span style=\"font-size:11px;color:#888;\">relais 1 of 2 aan</span></td>"
      "<td class=\"value\">%lu u %02lu min (sinds %s)</td>"
      "<td class=\"control\"><a class=\"btn\" href=\"#\" onclick=\"if(confirm('Branduren-teller op 0 zetten?')){var d=new Date();"
      "fetch('/burn_reset?t='+(Math.floor(d.getTime()/1000)-d.getTimezoneOffset()*60));setTimeout(function(){location.reload();},2000);}return false;\">op 0</a></td></tr>",
      (unsigned long)(burn_sec / 3600UL), (unsigned long)((burn_sec / 60UL) % 60UL), since);
  }
  p->printf("<tr%s><td class=\"label\">Duty-cyclus (laatste 4u)</td><td class=\"value\" id=\"v-duty\" colspan=\"2\">%.0f %%</td></tr>", HH, getDutyPercent());
  p->printf("<tr%s><td class=\"label\">Hysterese<br><span style=\"font-size:11px;color:#888;\">instelbaar in Settings</span></td><td class=\"value\" id=\"v-hcv\" colspan=\"2\">&plusmn;%.1f &deg;C</td></tr>", HR, hyst_cv);   // v1.18b: enkel bij relais
  p->print("</table></div>");

  // v1.18b: blok 2 = Metingen: alle sensoren in één tabel (temp, vocht, status)
  {
    const char* TH = "<td class=\"value\" style=\"background:none;color:#369;font-weight:bold;\">";
    p->printf("<div class=\"group-title\">Metingen</div><table>"
      "<tr><td class=\"label\"></td>%sTemp</td>%sVocht</td>%sStatus</td></tr>", TH, TH, TH);
    // regeling: welke temperatuur gebruikt de verwarming
    char rtTxt[24], rtSt[40];
    const char* rtCol;
    if (plxActive()) {
      if (plxFresh() && !isnan(plx_t)) snprintf(rtTxt, sizeof(rtTxt), "%.1f &deg;C", plx_t); else strlcpy(rtTxt, "n.v.t.", sizeof(rtTxt));
      strlcpy(rtSt, plxStatusText(), sizeof(rtSt));
      rtCol = plxFresh() ? "#2a9d2a" : "#c00";
    } else {
      if (room_temp_reliable) snprintf(rtTxt, sizeof(rtTxt), "%.1f &deg;C", room_temp); else strlcpy(rtTxt, "n.v.t.", sizeof(rtTxt));
      strlcpy(rtSt, !room_temp_reliable ? "geen bruikbare sensor" : (room_temp_fallback ? "reservesensor" : "OK"), sizeof(rtSt));
      rtCol = !room_temp_reliable ? "#c00" : (room_temp_fallback ? "#e67e22" : "#2a9d2a");
    }
    p->printf("<tr%s><td class=\"label\"><b>&#9654; Regeling</b><br><span style=\"font-size:11px;color:#888;\">bron: <span id=\"v-rtsrc\">%s</span></span></td>"
      "<td class=\"value\" id=\"v-rt\"><b>%s</b></td><td class=\"value\">&ndash;</td><td class=\"value\" style=\"color:%s;\">%s</td></tr>",
      HH, plxActive() ? "Proliphix" : room_source, rtTxt, rtCol, rtSt);
    // Proliphix
    if (plxActive()) {
      char t[24];
      if (plxFresh() && !isnan(plx_t)) snprintf(t, sizeof(t), "%.1f &deg;C", plx_t); else strlcpy(t, "n.v.t.", sizeof(t));
      p->printf("<tr><td class=\"label\">Proliphix (thermostaat)</td><td class=\"value\" id=\"v-plxt\">%s</td><td class=\"value\">&ndash;</td>"
        "<td class=\"value\" style=\"color:%s;\">%s</td></tr>", t, plxFresh() ? "#2a9d2a" : "#c00", plxFresh() ? "OK" : plxStatusText());
    }
    // DHT22
    {
      char tt[32], hh[32], st[48];
      if (!dht_ever_valid) { strlcpy(tt, "n.v.t.", sizeof(tt)); strlcpy(hh, "n.v.t.", sizeof(hh)); }
      else if (!dht_ok)    { strlcpy(tt, "n.v.t.", sizeof(tt)); strlcpy(hh, "n.v.t.", sizeof(hh)); }
      else { snprintf(tt, sizeof(tt), "%.1f &deg;C", temp_dht); snprintf(hh, sizeof(hh), "%.1f %%", humi); }
      if (dht_ok) strlcpy(st, "OK", sizeof(st));
      else snprintf(st, sizeof(st), "UIT: %u fouten op rij", (unsigned)dht_fail_streak);
      p->printf("<tr><td class=\"label\">DHT22</td><td class=\"value\" id=\"v-t2\">%s</td><td class=\"value\" id=\"v-h\">%s</td>"
        "<td class=\"value\" id=\"v-dhts\" style=\"color:%s;\">%s</td></tr>", tt, hh, dht_ok ? "#2a9d2a" : "#c00", st);
    }
    // DS18B20 (de boilervoeler staat ook in het SWW-blok)
    if (ds_count == 0)
      p->print("<tr><td class=\"label\">DS18B20</td><td class=\"value\">n.v.t.</td><td class=\"value\">&ndash;</td><td class=\"value\" style=\"color:#c00;\">geen gevonden</td></tr>");
    for (int i = 0; i < ds_count; i++) {
      bool miss = ds_fail_streak[i] >= DS_FAIL_THRESHOLD;
      p->printf("<tr><td class=\"label\">%s%s</td><td class=\"value\" id=\"v-dsall-%d\">%s</td><td class=\"value\">&ndash;</td>"
        "<td class=\"value\" style=\"color:%s;\">%s</td></tr>",
        ds_nicknames[i], dsRoleLabel(i), i, miss ? "n.v.t." : (String(temp_ds_arr[i], 1) + " &deg;C").c_str(),
        miss ? "#c00" : "#2a9d2a", miss ? "ontbreekt" : "OK");
    }
    // dauwpunt (uit de DHT22)
    p->printf("<tr><td class=\"label\">Dauwpunt<br><span style=\"font-size:11px;color:#888;\">uit DHT22</span></td><td class=\"value\" id=\"v-dp\">%s</td><td class=\"value\">&ndash;</td><td class=\"value\"></td></tr>",
      dew_valid ? (String(dew, 1) + " &deg;C").c_str() : (dew_enabled ? "onbekend &mdash; beveiliging gepauzeerd" : "n.v.t."));
    // melding
    if (plxActive())
      p->print("<tr><td class=\"label\">Melding</td><td class=\"value\" id=\"v-tm\" colspan=\"3\" style=\"color:#666;\">Verwarming via Proliphix &mdash; eigen sensoren enkel ter info</td></tr>");
    else {
      const char* tm_color = !room_temp_reliable ? "#c00" : (room_temp_fallback ? "#e67e22" : "#2a9d2a");
      p->printf("<tr><td class=\"label\">Melding</td><td class=\"value\" id=\"v-tm\" colspan=\"3\" style=\"color:%s;\">%s</td></tr>", tm_color, temp_melding);
    }
    p->print("</table>");
  }

  // v1.18c: blok Proliphix-details (alleen lezen)
  if (plxActive()) writePlxDetails(p);

  // v1.12: zonder SWW-boiler het hele blok verbergen (elementen blijven bestaan voor de live-update)
  p->printf("<div%s><div class=\"group-title\">&#128703; SWW boiler</div><table>", feat_sww ? "" : " style=\"display:none\"");
  p->printf("<tr><td class=\"label\">Automatische modus</td><td class=\"value\" id=\"v-swauto\">%s</td>"
    "<td class=\"control\"><form action=\"/toggle_sww_auto\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\">"
    "<label class=\"switch\"><input type=\"checkbox\" id=\"cb-swauto\"%s onchange=\"submitAjax(this.form);\">"
    "<span class=\"slider-switch\"></span></label></form></td></tr>",
    sww_auto ? "AAN" : "UIT", sww_auto ? " checked" : "");
  p->printf("<tr><td class=\"label\">Relais 2 (handmatig)<br><span style=\"font-size:11px;color:#888;\">genegeerd in automatisch</span></td>"
    "<td class=\"value\" id=\"v-sw2man\">%s</td>"
    "<td class=\"control\"><form action=\"/toggle_relay2_manual\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\">"
    "<label class=\"switch\"><input type=\"checkbox\" id=\"cb-sw2man\"%s onchange=\"submitAjax(this.form);\">"
    "<span class=\"slider-switch\"></span></label></form></td></tr>",
    relay2_manual ? "AAN" : "UIT", relay2_manual ? " checked" : "");
  p->printf("<tr><td class=\"label\">Boiler-setpoint</td><td class=\"value\" id=\"v-bsp\">%d &deg;C</td>"
    "<td class=\"control\"><form action=\"/set_boiler_setpoint\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\">"
    "<input type=\"range\" class=\"slider\" id=\"sl-bsp\" name=\"value\" min=\"%d\" max=\"60\" value=\"%d\" onchange=\"submitAjax(this.form);\">"
    "</form></td></tr>", boiler_setpoint, sww_min, boiler_setpoint);
  p->printf("<tr><td class=\"label\">Boilertemperatuur (%s)</td><td class=\"value\" id=\"v-bt\" colspan=\"2\">%s</td></tr>",
    ds_boiler >= 0 ? ds_nicknames[ds_boiler] : "geen sensor", boiler_temp_reliable ? (String(temp_boiler, 1) + " &deg;C").c_str() : "n.v.t.");
  p->printf("<tr><td class=\"label\">SWW-pomp</td><td class=\"value\" id=\"v-swon\" colspan=\"2\">"
    "<span class=\"dot\" style=\"background:%s\"></span> %s</td></tr>",
    sww_on ? "#0077cc" : "#bbb", sww_on ? "AAN" : "UIT");
  p->printf("<tr><td class=\"label\">Hysterese<br><span style=\"font-size:11px;color:#888;\">instelbaar in Settings</span></td><td class=\"value\" id=\"v-hsww\" colspan=\"2\">&plusmn;%.1f &deg;C</td></tr>", hyst_sww);
  p->printf("<tr><td class=\"label\">Melding</td><td class=\"value\" id=\"v-btm\" colspan=\"2\" style=\"color:#e67e22;\">%s</td></tr>", boiler_melding);
  p->print("</table></div>");   // v1.12: einde SWW-blok

  char hexcol[8]; snprintf(hexcol, sizeof(hexcol), "#%02x%02x%02x", neo_r, neo_g, neo_b);
  p->print("<div class=\"group-title\">&#128161; Verlichting</div><table>");
  p->printf("<tr><td class=\"label\">OMGEVINGSLICHT (donker=0)</td><td class=\"value\" id=\"v-ldr\" colspan=\"2\">%d</td></tr>", light_ldr);
  p->printf("<tr><td class=\"label\">&#128719; Bed-modus<br><span style=\"font-size:11px;color:#888;\">dwingt pixel 0 uit</span></td>"
    "<td class=\"value\" id=\"v-bed\">%s</td>"
    "<td class=\"control\"><form action=\"/toggle_bed\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\">"
    "<label class=\"switch\"><input type=\"checkbox\" id=\"cb-bed\"%s onchange=\"submitAjax(this.form);\">"
    "<span class=\"slider-switch\"></span></label></form></td></tr>",
    bed ? "AAN" : "UIT", bed ? " checked" : "");
  p->printf("<tr><td class=\"label\">Kleur</td><td class=\"value\" id=\"rgb_val\">%d, %d, %d</td>"
    "<td class=\"control\"><input type=\"color\" id=\"colorPicker\" value=\"%s\" onchange=\"setNeoColor(this.value);\" "
    "style=\"width:48px;height:34px;border:none;cursor:pointer;padding:2px;\"></td></tr>",
    neo_r, neo_g, neo_b, hexcol);
  p->printf("<tr><td class=\"label\">Dim-snelheid</td><td class=\"value\" id=\"v-fd\">%d s</td>"
    "<td class=\"control\"><form action=\"/set_fade_duration\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\">"
    "<input type=\"range\" class=\"slider\" name=\"value\" min=\"1\" max=\"10\" value=\"%d\" onchange=\"submitAjax(this.form);\">"
    "</form></td></tr>", fade_duration, fade_duration);
  p->printf("<tr><td class=\"label\">Licht-aan tijd</td><td class=\"value\" id=\"v-lom\">%d min</td>"
    "<td class=\"control\"><form action=\"/set_light_on_min\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\">"
    "<input type=\"range\" class=\"slider\" name=\"value\" min=\"0\" max=\"30\" value=\"%d\" onchange=\"submitAjax(this.form);\">"
    "</form></td></tr>", light_on_min, light_on_min);
  p->printf("<tr><td class=\"label\">Pixel 0 (MOV1) modus</td><td class=\"value\" id=\"v-p0m\">%s</td>"
    "<td class=\"control\"><form action=\"/toggle_pixel_mode\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\">"
    "<label class=\"switch\"><input type=\"checkbox\" id=\"cb-p0m\"%s onchange=\"submitAjax(this.form);\">"
    "<span class=\"slider-switch\"></span></label></form></td></tr>",
    pixel0_mode == 1 ? "&#9995; MANUEEL" : "&#128260; AUTO", pixel0_mode == 1 ? " checked" : "");   // v1.28
  // Bed-modus overschrijft pixel 0 altijd (ook in MANUEEL) - dit is een bewuste
  // ontwerpkeuze (zie README sectie F), maar was voorheen onzichtbaar in de UI:
  // een AAN-toggle die genegeerd wordt omdat bed-modus actief staat, leek een bug.
  // Nu een expliciete statusrij + snelknop, zodat dit meteen duidelijk is.
  char shellyLbl[200];
  buildShellyLabel(0, shellyLbl, sizeof(shellyLbl));
  p->printf("<tr id=\"row-p0bed\" style=\"display:%s\"><td class=\"label\">&nbsp;&nbsp;%s%s</td>"
    "<td class=\"value\" colspan=\"2\"><span class=\"dot\" style=\"background:#bbb\"></span> "
    "Bed-modus actief &rarr; geforceerd UIT "
    "<button type=\"button\" style=\"margin-left:6px;padding:2px 8px;font-size:11px;\" "
    "onclick=\"fetch('/toggle_bed').then(()=&gt;updateValues());\">zet bed-modus uit</button></td></tr>",
    bed ? "" : "none", pixel_nicknames[0], shellyLbl);
  // Pixel 0 in MANUEEL (en niet in bed-modus): zelfde class="cb-pix"/class="pixdot"
  // patroon als pixels 1+, zodat de generieke /json-lus hieronder deze rij mee-update.
  p->printf("<tr id=\"row-p0on\" style=\"display:%s\"><td class=\"label\">&nbsp;&nbsp;%s%s</td>"
    "<td class=\"value\"><span class=\"dot pixdot\" data-idx=\"0\" style=\"background:%s\"></span></td>"
    "<td class=\"control\"><form action=\"/toggle_pixel\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\">"
    "<input type=\"hidden\" name=\"idx\" value=\"0\">"
    "<label class=\"switch\"><input type=\"checkbox\" class=\"cb-pix\" data-idx=\"0\"%s onchange=\"submitAjax(this.form);\">"
    "<span class=\"slider-switch\"></span></label></form></td></tr>",
    (!bed && pixel0_mode == 1) ? "" : "none", pixel_nicknames[0], shellyLbl, pixel_on[0] ? hexcol : "#bbb", pixel_on[0] ? " checked" : "");
  // Pixel 0 in AUTO (en niet in bed-modus): alleen statusdot, geen schakelaar
  p->printf("<tr id=\"row-p0auto\" style=\"display:%s\"><td class=\"label\">&nbsp;&nbsp;%s%s</td>"
    "<td class=\"value\" colspan=\"2\"><span class=\"dot pixdot\" data-idx=\"0\" style=\"background:%s\"></span></td></tr>",
    (!bed && pixel0_mode == 0) ? "" : "none", pixel_nicknames[0], shellyLbl, pixel_on[0] ? hexcol : "#bbb");
  for (int i = 1; i < pixels_num; i++) {
    buildShellyLabel(i, shellyLbl, sizeof(shellyLbl));
    if (pixel_off_min[i] > 0) {   // v1.30: resterende tijd (bij het laden van de pagina)
      size_t n = strlen(shellyLbl);
      unsigned long el = (pixel_on[i] && pixel_timing[i]) ? (millis() - pixel_on_ms[i]) / 60000UL : 0;
      int left = max(0, pixel_off_min[i] - (int)el);
      if (pixel_on[i]) snprintf(shellyLbl + n, sizeof(shellyLbl) - n, "<br><small>uit over %d min</small>", left);
      else             snprintf(shellyLbl + n, sizeof(shellyLbl) - n, "<br><small>auto-uit %d min</small>", pixel_off_min[i]);
    }
    p->printf("<tr><td class=\"label\">&nbsp;&nbsp;%s%s</td><td class=\"value\"><span class=\"dot pixdot\" data-idx=\"%d\" style=\"background:%s\"></span></td>"
      "<td class=\"control\"><form action=\"/toggle_pixel\" method=\"get\" onsubmit=\"event.preventDefault();submitAjax(this);\">"
      "<input type=\"hidden\" name=\"idx\" value=\"%d\">"
      "<label class=\"switch\"><input type=\"checkbox\" class=\"cb-pix\" data-idx=\"%d\"%s onchange=\"submitAjax(this.form);\">"
      "<span class=\"slider-switch\"></span></label></form></td></tr>",
      pixel_nicknames[i], shellyLbl, i, pixel_on[i] ? hexcol : "#bbb", i, i, pixel_on[i] ? " checked" : "");
  }
  p->print("</table>");

  // v1.21: verbruik lampen (Shelly-metingen)
  if (lampAnyShelly()) {
    const char* TH3 = "<td class=\"value\" style=\"background:none;color:#369;font-weight:bold;\">";
    p->printf("<div class=\"group-title\">Verbruik stopcontacten</div><table>"
      "<tr><td class=\"label\"></td>%sNu</td>%sVerbruik</td>%sStatus</td></tr>", TH3, TH3, TH3);
    float tw = 0, twh = 0; bool tany = false;
    for (int i = 0; i < pixels_num; i++) {
      if (shelly_count[i] == 0) continue;
      char nicks[96] = "";
      for (int j = 0; j < shelly_count[i]; j++) { if (j) strlcat(nicks, ", ", sizeof(nicks)); strlcat(nicks, shelly_nick[i][j], sizeof(nicks)); }
      int ok = 0;
      for (int j = 0; j < shelly_count[i]; j++) if (sh_ok_ms[i][j] && millis() - sh_ok_ms[i][j] < LAMP_FRESH_MS) ok++;
      float w = lampW(i);
      if (!isnan(w)) { tw += w; tany = true; }
      twh += lamp_wh[i];
      char wt[16]; if (isnan(w)) strlcpy(wt, "&ndash;", sizeof(wt)); else snprintf(wt, sizeof(wt), "%.0f W", w);
      p->printf("<tr><td class=\"label\">%s<br><span style=\"font-size:11px;color:#888;\">%s</span></td>"
        "<td class=\"value\">%s</td><td class=\"value\">%.2f kWh</td><td class=\"value\" style=\"color:%s;\">%s</td></tr>",
        pixel_nicknames[i], nicks, wt, lamp_wh[i] / 1000.0f,
        ok == shelly_count[i] ? "#2a9d2a" : "#c00",
        ok == shelly_count[i] ? "OK" : (ok == 0 ? "geen meting" : "deels"));
    }
    char since[24] = "onbekend";
    if (lamp_reset_t > 0) { time_t tt = (time_t)lamp_reset_t; struct tm tmv; gmtime_r(&tt, &tmv);
      snprintf(since, sizeof(since), "%02d/%02d/%04d", tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900); }
    char twt[16]; if (tany) snprintf(twt, sizeof(twt), "%.0f W", tw); else strlcpy(twt, "&ndash;", sizeof(twt));
    p->printf("<tr><td class=\"label\"><b>Totaal</b><br><span style=\"font-size:11px;color:#888;\">sinds %s</span></td>"
      "<td class=\"value\"><b>%s</b></td><td class=\"value\"><b>%.2f kWh</b></td>"
      "<td class=\"control\"><a class=\"btn\" href=\"#\" onclick=\"if(confirm('Verbruik lampen op 0 zetten?')){var d=new Date();"
      "fetch('/lamp_reset?t='+(Math.floor(d.getTime()/1000)-d.getTimezoneOffset()*60));setTimeout(function(){location.reload();},2000);}return false;\">op 0</a></td></tr></table>",
      since, twt, twh / 1000.0f);
  }

  p->print("<div class=\"group-title\">Beweging</div><table>");
  p->printf("<tr><td class=\"label\" id=\"v-movlbl\">PIR MOV1 trig/%d min</td><td class=\"value\" id=\"v-mov\" colspan=\"2\">%d</td></tr>", sheets_interval_min, mov1_triggers);
  p->print("</table>");

  // v1.14: Energie (P1-meter), enkel als een IP is ingevuld; waarden via live-update (pa..pv uit /json)
  if (p1_ip[0]) {
    p->printf("<div class=\"group-title\">&#9889; Energie (P1-meter)</div><table>"
      "<tr><td class=\"label\">Status<br><span style=\"font-size:11px;color:#888;\">HomeWizard %s &middot; %u OK / %u fouten</span></td><td class=\"value\" id=\"v-p1st\" colspan=\"2\">&hellip;</td></tr>",
      p1_ip, (unsigned)p1_ok_total, (unsigned)p1_fail_total);
    p->print("<tr><td class=\"label\">Vermogen nu<br><span style=\"font-size:11px;color:#888;\">negatief = injectie</span></td><td class=\"value\" id=\"v-p1w\" colspan=\"2\">&hellip;</td></tr>"
      "<tr><td class=\"label\">Per fase L1 / L2 / L3</td><td class=\"value\" id=\"v-p1ph\" colspan=\"2\">&hellip;</td></tr>"
      "<tr><td class=\"label\">Kwartiervermogen / maandpiek<br><span style=\"font-size:11px;color:#888;\">capaciteitstarief</span></td><td class=\"value\" id=\"v-p1cap\" colspan=\"2\">&hellip;</td></tr>"
      "<tr><td class=\"label\">Tarief</td><td class=\"value\" id=\"v-p1tar\" colspan=\"2\">&hellip;</td></tr>"
      "<tr><td class=\"label\">Afname dag / nacht</td><td class=\"value\" id=\"v-p1imp\" colspan=\"2\">&hellip;</td></tr>"
      "<tr><td class=\"label\">Injectie dag / nacht</td><td class=\"value\" id=\"v-p1exp\" colspan=\"2\">&hellip;</td></tr>"
      "<tr><td class=\"label\">Spanning L1 / L2 / L3</td><td class=\"value\" id=\"v-p1u\" colspan=\"2\">&hellip;</td></tr>"
      "<tr><td class=\"label\">Stroom L1 / L2 / L3</td><td class=\"value\" id=\"v-p1i\" colspan=\"2\">&hellip;</td></tr>"
      "<tr><td class=\"label\">Gas<br><span style=\"font-size:11px;color:#888;\">tijdstip van de laatste gasmeting</span></td><td class=\"value\" id=\"v-p1gas\" colspan=\"2\">&hellip;</td></tr>"
      "<tr><td class=\"label\">Lange stroomonderbrekingen / Wi-Fi dongle</td><td class=\"value\" id=\"v-p1diag\" colspan=\"2\">&hellip;</td></tr>"
      "</table>");
  }

  p->print("<div class=\"group-title\">Logging</div><table>");
  { char gasTxt[32];
    if (strlen(gas_url) == 0) strlcpy(gasTxt, "UIT (geen URL ingesteld)", sizeof(gasTxt));
    else snprintf(gasTxt, sizeof(gasTxt), "AAN (elke %d min)", sheets_interval_min);
    p->printf("<tr><td class=\"label\">Google Sheets</td><td class=\"value\" id=\"v-gas\" colspan=\"2\">%s</td></tr>", gasTxt);
  }
  p->printf("<tr><td class=\"label\">Laatste resultaat</td><td class=\"value\" id=\"v-gcode\" colspan=\"2\">%s</td></tr>",
    sheets_last_post == 0 ? "nog niet geprobeerd"
      : ((sheets_last_code == 200 || sheets_last_code == 302 || sheets_last_code == 303)
          ? (String("OK (HTTP ") + String(sheets_last_code) + ")").c_str()
          : String("HTTP " + String(sheets_last_code)).c_str()));
  p->print("</table>");

  p->print("<div class=\"group-title\">Controller</div><table>");
  p->printf("<tr><td class=\"label\">IP-adres</td><td class=\"value\" colspan=\"2\">%s</td></tr>",
    ap_mode_active ? "192.168.4.1 (AP-modus)" : WiFi.localIP().toString().c_str());
  p->printf("<tr><td class=\"label\">mDNS-naam</td><td class=\"value\" colspan=\"2\">%s</td></tr>",
    ap_mode_active ? "n.v.t. (AP-modus)" : (String("http://") + mdns_name + ".local/").c_str());
  if (!ap_mode_active) {   // v1.14d: DNS-servers die de controller nu echt gebruikt
    String d0 = WiFi.dnsIP(0).toString(), d1 = WiFi.dnsIP(1).toString();
    p->printf("<tr><td class=\"label\">DNS<br><span style=\"font-size:11px;color:#888;\">%s</span></td>"
              "<td class=\"value\" colspan=\"2\">%s &middot; %s</td></tr>",
              static_ip_used ? "vast IP: router + reserve" : "via DHCP (router)", d0.c_str(), d1.c_str());
  }
  {   // v1.15: login
    char lb[200];
    if (!authActive()) snprintf(lb, sizeof(lb), "uit%s", (auth_user[0] && !auth_pass[0]) ? " (gebruiker ingesteld, maar nog geen wachtwoord)" : "");
    else snprintf(lb, sizeof(lb), "aan (%s) &middot; landingspagina buiten: %s &middot; foute pogingen %u, blokkeringen %u",
                  auth_user, auth_ext_open ? "open" : "login", (unsigned)auth_fail_total, (unsigned)auth_block_total);
    p->printf("<tr><td class=\"label\">Login<br><span style=\"font-size:11px;color:#888;\">deze verbinding: %s</span></td>"
              "<td class=\"value\" colspan=\"2\">%s</td></tr>", isLocalClient(request) ? "eigen netwerk" : "van buitenaf", lb);
  }
  p->printf("<tr><td class=\"label\">Wi-Fi RSSI</td><td class=\"value\" id=\"v-rssi\" colspan=\"2\">%d dBm</td></tr>", ap_mode_active ? 0 : WiFi.RSSI());
  p->printf("<tr><td class=\"label\">MAC-adres</td><td class=\"value\" colspan=\"2\">%s</td></tr>", mac_address);
  p->printf("<tr><td class=\"label\">Vrije heap</td><td class=\"value\" id=\"v-heap\" colspan=\"2\">%u KB</td></tr>", (unsigned)(ESP.getFreeHeap()/1024));
  p->printf("<tr><td class=\"label\">Grootste blok</td><td class=\"value\" id=\"v-lb\" colspan=\"2\">%u KB</td></tr>", (unsigned)(ESP.getMaxAllocHeap()/1024));
  p->printf("<tr><td class=\"label\">Crash-teller</td><td class=\"value\" id=\"v-crash\" colspan=\"2\">%u</td></tr>", (unsigned)getCrashCount());
  p->printf("<tr><td class=\"label\">Laatste reset-reden</td><td class=\"value\" colspan=\"2\">%s</td></tr>", reset_reason_txt);
  p->printf("<tr><td class=\"label\">Opstartteller</td><td class=\"value\" colspan=\"2\">%u</td></tr>", (unsigned)boot_count);
  { // v1.10: NVS-bezetting (een volle NVS bewaart instellingen stilletjes niet meer)
    nvs_stats_t st;
    p->print(F("<tr><td class=\"label\">NVS-geheugen<br><span style=\"font-size:11px;color:#888;\">vakjes per naamruimte</span></td><td class=\"value\" colspan=\"2\">"));
    if (nvs_get_stats(NULL, &st) == ESP_OK)
      p->printf("%u van %u gebruikt &middot; %u vrij", (unsigned)st.used_entries, (unsigned)st.total_entries, (unsigned)st.free_entries);
    else
      p->print(F("niet leesbaar"));
    NvsNs ns[24];
    int n = nvsListNamespaces(ns, 24);
    p->print(F("<br><span style=\"font-size:12px;\">"));
    for (int i = 0; i < n; i++)
      p->printf("%s%s %u%s", i ? " &middot; " : "", ns[i].name, (unsigned)ns[i].used,
                nvsKnownNamespace(ns[i].name) ? "" : " <b style=\"color:#c60\">(niet van deze sketch)</b>");
    p->print(F("</span></td></tr>"));
  }
  // v1.18b: diagnose (was verspreid boven op de pagina)
  if (plxActive())
    p->printf("<tr><td class=\"label\">Proliphix</td><td class=\"value\" colspan=\"2\">%s &middot; %u OK / %u fouten &middot; laatste HTTP %d</td></tr>",
      plx_ip, (unsigned)plx_ok_total, (unsigned)plx_fail_total, plx_last_code);
  { char dhtTxt[96];
    if (dht_ok) strlcpy(dhtTxt, "OK", sizeof(dhtTxt));
    else if (!dht_ever_valid) snprintf(dhtTxt, sizeof(dhtTxt), "UIT: nog nooit gelezen (%u fouten op rij)", (unsigned)dht_fail_streak);
    else snprintf(dhtTxt, sizeof(dhtTxt), "UIT: %u fouten op rij, laatste geldige %lu s geleden", (unsigned)dht_fail_streak, (millis() - dht_last_valid_ms) / 1000UL);
    p->printf("<tr><td class=\"label\">DHT22<br><span style=\"font-size:11px;color:#888;\">totaal fouten %u, herinit %u</span></td><td class=\"value\" colspan=\"2\">%s</td></tr>",
      (unsigned)dht_fail_total, (unsigned)dht_reinit_count, dhtTxt);
  }
  { // v1.5: DHT22 power cycle (relais 3)
    const char* pcst = dhtpc_state == PC_IDLE ? "rust" : dhtpc_state == PC_OFF ? "voeding UIT" : dhtpc_state == PC_WARMUP ? "opwarmen" : "controle";
    char lastTxt[40];
    if (!dhtpc_ever) strlcpy(lastTxt, "nog niet", sizeof(lastTxt));
    else if (dhtpc_state != PC_IDLE) strlcpy(lastTxt, "bezig", sizeof(lastTxt));
    else snprintf(lastTxt, sizeof(lastTxt), "%lu s geleden", (millis() - dhtpc_last_end) / 1000UL);
    p->printf("<tr><td class=\"label\">DHT22 power cycle (relais 3)<br><span style=\"font-size:11px;color:#888;\">%u mislukt op rij; auto na %d fouten</span></td>"
      "<td class=\"value\" colspan=\"2\">%u keer &mdash; nu: %s &mdash; laatste: %s &nbsp; <a class=\"btn\" href=\"/dht_reset\">DHT22 nu resetten</a></td></tr>",
      (unsigned)dhtpc_attempts, DHT_PC_TRIGGER_FAILS, (unsigned)dhtpc_total, pcst, lastTxt);
  }
  p->printf("<tr><td class=\"label\">DS18B20 gevonden</td><td class=\"value\" id=\"v-dsc\" colspan=\"2\">%d %s</td></tr>",
    ds_count, ds_count == 0 ? "(RoomSense niet aangesloten?)" : "");
  p->printf("<tr><td class=\"label\">DS18B20 mislukte lezingen</td><td class=\"value\" colspan=\"2\">%u (sinds boot)</td></tr>", (unsigned)ds_fail_total);
  p->printf("<tr><td class=\"label\">Google-POST fouten<br><span style=\"font-size:11px;color:#888;\">te laat = verstuurd, antwoord na 10 s</span></td><td class=\"value\" colspan=\"2\">%u &middot; te laat %u (laatste duur %lu ms)</td></tr>", (unsigned)sheets_fail_total, (unsigned)sheets_slow_total, sheets_last_ms);
  p->printf("<tr><td class=\"label\">Firmware</td><td class=\"value\" colspan=\"2\">v%s</td></tr>", VH_VERSION);
  p->print("</table>");

  // ============== LIVE-REFRESH SCRIPT (loopt in browser, geen ESP32-heap-impact) ==============
  p->print("<script>"
    "function dot(v,col){return '<span class=\"dot\" style=\"background:'+(v?(col||'#2a9d2a'):'#bbb')+'\"></span>';}"
    "function toHex(v){return ('0'+Math.round(v).toString(16)).slice(-2);}"
    "var lastHex='#ffffff';"
    "window.lastUptime=0;"
    "function setNeoColor(hex){"
      "var r=parseInt(hex.slice(1,3),16),g=parseInt(hex.slice(3,5),16),b=parseInt(hex.slice(5,7),16);"
      "var rv=document.getElementById('rgb_val');if(rv)rv.textContent=r+', '+g+', '+b;"
      "lastHex=hex;"
      "fetch('/setcolor?r='+r+'&g='+g+'&b='+b).then(()=>updateValues());}"
    "function updateClock(){"
      "var el=document.getElementById('hdr-clock');if(!el)return;"
      "var n=new Date();"
      "var s=document.getElementById('status');var st=s?s.textContent:'';"
      "el.innerHTML='uptime '+window.lastUptime+' s &nbsp;|&nbsp; '+n.toLocaleDateString('nl-BE')+' '+n.toLocaleTimeString('nl-BE')+' <span id=\"status\">'+st+'</span>';}"
    "function updateValues(){"
      "fetch('/json?'+Date.now(),{cache:'no-store'}).then(r=>r.json()).then(data=>{"
        "window.lastUptime=data.a;"
        "lastHex='#'+toHex(data.o)+toHex(data.p)+toHex(data.q);"
        "var g=id=>document.getElementById(id);"
        "if(g('v-rssi'))g('v-rssi').textContent=data.u+' dBm';"
        // v1.14: P1-meter
        "var f=function(v,d,u){return (v==null)?'&ndash;':v.toLocaleString('nl-BE',{minimumFractionDigits:d,maximumFractionDigits:d})+(u?' '+u:'');};"
        "if(g('v-p1st')){var st=['OK','geen antwoord','niet ingesteld','ongeldige data'][data.pa]||'?';"
          "g('v-p1st').textContent=st;g('v-p1st').style.color=(data.pa===0)?'#2a9d2a':'#c00';}"
        "if(g('v-p1w'))g('v-p1w').innerHTML=f(data.pb,0,'W');"
        "if(g('v-p1ph'))g('v-p1ph').innerHTML=f(data.pc,0,'W')+' / '+f(data.pd,0,'W')+' / '+f(data.pe,0,'W');"
        "if(g('v-p1cap'))g('v-p1cap').innerHTML=f(data.pk,0,'W')+' / '+f(data.pl,0,'W');"
        "if(g('v-p1tar'))g('v-p1tar').innerHTML=(data.pj==null)?'&ndash;':(data.pj==1?'&#9728;&#65039; dag (1)':(data.pj==2?'&#127769; nacht (2)':data.pj));"
        "if(g('v-p1imp'))g('v-p1imp').innerHTML=f(data.pf,3,'kWh')+' / '+f(data.pg,3,'kWh');"
        "if(g('v-p1exp'))g('v-p1exp').innerHTML=f(data.ph,3,'kWh')+' / '+f(data.pi,3,'kWh');"
        "if(g('v-p1u'))g('v-p1u').innerHTML=f(data.pm,1,'V')+' / '+f(data.pn,1,'V')+' / '+f(data.po,1,'V');"
        "if(g('v-p1i'))g('v-p1i').innerHTML=f(data.pp,2,'A')+' / '+f(data.pq,2,'A')+' / '+f(data.pr,2,'A');"
        "if(g('v-p1gas')){var ts=data.pt?(' &middot; '+data.pt.substr(4,2)+'/'+data.pt.substr(2,2)+' '+data.pt.substr(6,2)+':'+data.pt.substr(8,2)):'';"
          "g('v-p1gas').innerHTML=f(data.ps,3,'m&sup3;')+ts;}"
        "if(g('v-p1diag'))g('v-p1diag').innerHTML=f(data.pu,0,'')+' / '+f(data.pv,0,'%');"
        "if(g('v-heap'))g('v-heap').textContent=data.v+' KB';"
        "if(g('v-lb'))g('v-lb').textContent=data.w+' KB';"
        "if(g('v-t2'))g('v-t2').innerHTML=(data.e==null)?'n.v.t.':data.e.toFixed(1)+' &deg;C';"
        "if(g('v-h'))g('v-h').innerHTML=(data.f==null)?'n.v.t.':data.f.toFixed(1)+' %';"
        "if(g('v-plxt'))g('v-plxt').innerHTML=(data.plx_t==null)?'n.v.t.':data.plx_t.toFixed(1)+' &deg;C';"
        "if(g('v-dhts')){g('v-dhts').textContent=(data.B===0)?'OK':'UIT: '+data.B+' fouten op rij';g('v-dhts').style.color=(data.B===0)?'#2a9d2a':'#c00';}"
        "if(g('v-dp'))g('v-dp').innerHTML=(data.f==null)?'n.v.t.':data.g.toFixed(1)+' &deg;C';"
        "if(g('v-rt'))g('v-rt').innerHTML='<b>'+((data.d==null)?'n.v.t.':data.d.toFixed(1)+' &deg;C')+'</b>';"
        "if(g('v-plx')&&data.plx_tx)g('v-plx').textContent=data.plx_tx;"
        "if(g('v-bsp'))g('v-bsp').textContent=data.j+' \u00b0C';"
        "if(g('sl-bsp')&&document.activeElement.id!=='sl-bsp')g('sl-bsp').value=data.j;"
        "if(g('v-bt'))g('v-bt').innerHTML=data.k.toFixed(1)+' &deg;C';"
        "if(g('v-swon'))g('v-swon').innerHTML=dot(data.i,'#0077cc')+' '+(data.i?'AAN':'UIT');"
        "if(g('v-ldr'))g('v-ldr').textContent=data.l;"
        "if(g('v-mov'))g('v-mov').textContent=data.t;"
        "if(g('v-hsp'))g('v-hsp').textContent=data.c+' \u00b0C';"
        "if(g('sl-hsp')&&document.activeElement.id!=='sl-hsp')g('sl-hsp').value=data.c;"
        "if(g('v-hon'))g('v-hon').innerHTML=dot(data.b,'#e05c00')+' '+(data.b?'AAN':'UIT');"
        "if(g('cb-bed'))g('cb-bed').checked=!!data.n;"
        "if(g('v-bed'))g('v-bed').textContent=data.n?'AAN':'UIT';"
        "if(g('cb-p0m'))g('cb-p0m').checked=(data.s===1);"
        "if(g('v-p0m'))g('v-p0m').textContent=(data.s===1)?'\u270B MANUEEL':'\u{1F504} AUTO';"
        "if(g('row-p0bed'))g('row-p0bed').style.display=data.n?'':'none';"
        "if(g('row-p0on'))g('row-p0on').style.display=(!data.n&&data.s===1)?'':'none';"
        "if(g('row-p0auto'))g('row-p0auto').style.display=(!data.n&&data.s===0)?'':'none';"
        "if(g('rgb_val'))g('rgb_val').textContent=data.o+', '+data.p+', '+data.q;"
        "if(g('colorPicker')&&document.activeElement.id!=='colorPicker')g('colorPicker').value=lastHex;"
        "var ponBits=(data.r||'P=').slice(2);"
        "document.querySelectorAll('.cb-pix').forEach(cb=>{"
          "var i=parseInt(cb.getAttribute('data-idx'));"
          "cb.checked=(ponBits.charAt(i)==='1');});"
        "document.querySelectorAll('.pixdot').forEach(sp=>{"
          "var i=parseInt(sp.getAttribute('data-idx'));"
          "sp.style.background=(ponBits.charAt(i)==='1')?lastHex:'#bbb';});"
      "}).catch(e=>console.error(e));}"
    "function submitAjax(form){"
      "const p=new URLSearchParams();"
      "for(const el of form.elements){if(el.name)p.append(el.name,el.value);}"
      "const url=p.toString()?form.action+'?'+p.toString():form.action;"
      "fetch(url).then(r=>{if(r.ok){"
        "const cb=form.querySelector('input[type=checkbox]');"   // v1.14c: AAN/UIT-tekst naast de schakelaar bijwerken
        "if(cb&&['cb-hauto','cb-rman','cb-swauto','cb-sw2man'].indexOf(cb.id)>=0){"
          "const v=document.getElementById('v-'+cb.id.slice(3));if(v)v.textContent=cb.checked?'AAN':'UIT';}"
        "updateValues();const s=document.getElementById('status');"
        "if(s){s.textContent='\\u2713';setTimeout(()=>{if(s)s.textContent='';},1500);}}}).catch(e=>console.error(e));}"
    "document.addEventListener('DOMContentLoaded',function(){"
      "updateValues();setInterval(updateValues,3000);setInterval(updateClock,1000);});"
    "</script>");

  p->print("</div></div></body></html>");
  request->send(p);
}

// ============== WEB-UI: SETTINGS ==============
void handleSettings(AsyncWebServerRequest *request) {
  AsyncResponseStream *p = request->beginResponseStream("text/html; charset=utf-8");
  p->print("<!DOCTYPE html><html><head><meta charset='utf-8'>"
            "<meta name='viewport' content='width=device-width, initial-scale=1'>"
            "<title>");
  p->print(room_id); p->print(" - Settings</title>");   // v1.14c
  writeSharedCSS(p);
  p->print("</head><body>");
  writeHeader(p);
  p->print("<div class=\"container\">");
  writeSidebar(p, "settings");
  p->print("<div class=\"main\">");

  p->print("<div class=\"group-title\">Algemeen</div>"
    "<form method=\"GET\" action=\"/save_settings\">"
    "<table>");
  p->printf("<tr><td class=\"label\">Room-naam</td><td class=\"control\"><input type=\"text\" name=\"rid\" value=\"%s\" maxlength=\"31\"></td></tr>", room_id);
  p->printf("<tr><td class=\"label\">Wi-Fi SSID</td><td class=\"control\"><input type=\"text\" name=\"ssid\" value=\"%s\" maxlength=\"63\"></td></tr>", wifi_ssid);
  p->print("<tr><td class=\"label\">Wi-Fi wachtwoord</td><td class=\"control\"><input type=\"password\" name=\"pass\" value=\"\" placeholder=\"(ongewijzigd laten = zelfde)\" maxlength=\"63\"></td></tr>");
  p->printf("<tr><td class=\"label\">Static IP (leeg = DHCP)</td><td class=\"control\"><input type=\"text\" name=\"ip\" value=\"%s\" maxlength=\"19\"></td></tr>", static_ip_str);
  p->printf("<tr><td class=\"label\">mDNS-naam<br><span style=\"font-size:11px;color:#888;\">enkel a-z/0-9/streepjes, herstart nodig</span></td>"
    "<td class=\"control\"><input type=\"text\" name=\"mdns\" value=\"%s\" maxlength=\"31\"> .local</td></tr>", mdns_name);
  // v1.12: functies van dit huis
  p->printf("<tr><td class=\"label\"><b>Functie:</b> verwarming aanwezig<br><span style=\"font-size:11px;color:#888;\">nee = relais 1 altijd uit, bediening verborgen</span></td>"
    "<td class=\"control\"><select name=\"fheat\"><option value=\"1\"%s>Ja</option><option value=\"0\"%s>Nee</option></select></td></tr>",
    feat_heat ? " selected" : "", feat_heat ? "" : " selected");
  p->printf("<tr><td class=\"label\"><b>Functie:</b> SWW-boiler aanwezig<br><span style=\"font-size:11px;color:#888;\">nee = relais 2 altijd uit, SWW verborgen (bv. doorstromer)</span></td>"
    "<td class=\"control\"><select name=\"fsww\"><option value=\"1\"%s>Ja</option><option value=\"0\"%s>Nee</option></select></td></tr>",
    feat_sww ? " selected" : "", feat_sww ? "" : " selected");
  p->printf("<tr><td class=\"label\">Dauwpuntmarge (automatische modus)<br><span style=\"font-size:11px;color:#888;\">negatief toegestaan (-10 t/m 10): dan neem je zelf het vochtrisico</span></td><td class=\"control\"><input type=\"number\" name=\"dew\" step=\"0.5\" min=\"-10\" max=\"10\" value=\"%.1f\" style=\"width:60px;\"> &deg;C</td></tr>", dew_margin);
  p->printf("<tr><td class=\"label\">Dauwpuntbeveiliging<br><span style=\"font-size:11px;color:#888;\">uit = het setpoint geldt altijd, zonder verhoging door het dauwpunt</span></td>"
    "<td class=\"control\"><select name=\"dewen\"><option value=\"1\"%s>Aan</option><option value=\"0\"%s>Uit</option></select></td></tr>",
    dew_enabled ? " selected" : "", dew_enabled ? "" : " selected");
  p->printf("<tr><td class=\"label\">Hysterese verwarming<br><span style=\"font-size:11px;color:#888;\">band rond setpoint, min. 0,2&deg;C</span></td><td class=\"control\"><input type=\"number\" name=\"hystcv\" step=\"0.1\" min=\"0.2\" max=\"5\" value=\"%.1f\" style=\"width:60px;\"> &deg;C</td></tr>", hyst_cv);
  p->printf("<tr><td class=\"label\">Hysterese SWW<br><span style=\"font-size:11px;color:#888;\">band rond boiler-setpoint</span></td><td class=\"control\"><input type=\"number\" name=\"hystsww\" step=\"0.5\" min=\"0.5\" max=\"15\" value=\"%.1f\" style=\"width:60px;\"> &deg;C</td></tr>", hyst_sww);
  p->printf("<tr><td class=\"label\">Minimum kamer-setpoint (bewakingsdrempel)<br><span style=\"font-size:11px;color:#888;\">2-25 &deg;C, standaard 5. Laagste setpoint dat de regeling aanhoudt; de schuiver begint hier</span></td>"
    "<td class=\"control\"><input type=\"number\" name=\"hmin\" min=\"2\" max=\"25\" value=\"%d\" style=\"width:60px;\"> &deg;C</td></tr>", heat_min);
  p->printf("<tr><td class=\"label\">Minimum boiler-setpoint (bewakingsdrempel)<br><span style=\"font-size:11px;color:#888;\">3-50 &deg;C, standaard 10. Onder ongeveer 5 &deg;C bestaat vorstrisico voor de boiler</span></td>"
    "<td class=\"control\"><input type=\"number\" name=\"bmin\" min=\"3\" max=\"50\" value=\"%d\" style=\"width:60px;\"> &deg;C</td></tr>", sww_min);
  p->printf("<tr><td class=\"label\">LDR donker-drempel (donker onder deze waarde, 0-100)</td><td class=\"control\"><input type=\"number\" name=\"ldrdark\" min=\"0\" max=\"100\" value=\"%d\" style=\"width:60px;\"></td></tr>", LDR_DARK_THRESHOLD);
  p->printf("<tr><td class=\"label\">Aantal pixels (1-30, herstart nodig)</td><td class=\"control\"><input type=\"number\" name=\"pnum\" min=\"1\" max=\"30\" value=\"%d\" style=\"width:60px;\"></td></tr>", pixels_num);
  p->printf("<tr><td class=\"label\">Google Script URL<br><span style=\"font-size:11px;color:#888;\">leeg = logging uit</span></td>"
    "<td class=\"control\"><input type=\"text\" name=\"gas\" value=\"%s\" maxlength=\"199\" style=\"width:95%%;\"></td></tr>", gas_url);
  p->printf("<tr><td class=\"label\">HomeWizard P1 IP<br><span style=\"font-size:11px;color:#888;\">leeg = geen P1-meter; lokale API aan in de Energy-app, liefst vast IP</span></td>"
    "<td class=\"control\"><input type=\"text\" name=\"p1ip\" value=\"%s\" maxlength=\"39\" placeholder=\"192.168.x.y\" style=\"width:160px;\"></td></tr>", p1_ip);   // v1.14
  // v1.18: Proliphix-thermostaat
  p->printf("<tr><td class=\"label\">Verwarming via<br><span style=\"font-size:11px;color:#888;\">Proliphix = web-API van de thermostaat (zonder IP: toch relais 1)</span></td>"
    "<td class=\"control\"><select name=\"hvia\"><option value=\"0\"%s>Proliphix</option><option value=\"1\"%s>Relais 1</option></select></td></tr>",
    heat_via == 0 ? " selected" : "", heat_via == 1 ? " selected" : "");
  p->printf("<tr><td class=\"label\">Proliphix IP<br><span style=\"font-size:11px;color:#888;\">leeg = geen Proliphix; eventueel met :poort (bv. 192.168.20.30)</span></td>"
    "<td class=\"control\"><input type=\"text\" name=\"plxip\" value=\"%s\" maxlength=\"39\" placeholder=\"192.168.x.y\" style=\"width:160px;\"></td></tr>", plx_ip);
  p->printf("<tr><td class=\"label\">Proliphix gebruiker</td>"
    "<td class=\"control\"><input type=\"text\" name=\"plxuser\" value=\"%s\" maxlength=\"23\" autocomplete=\"off\" style=\"width:160px;\"></td></tr>", plx_user);
  p->printf("<tr><td class=\"label\">Proliphix wachtwoord<br><span style=\"font-size:11px;color:#888;\">leeg laten = niet wijzigen</span></td>"
    "<td class=\"control\"><input type=\"password\" name=\"plxpass\" value=\"\" maxlength=\"39\" autocomplete=\"new-password\" placeholder=\"%s\" style=\"width:160px;\"></td></tr>",
    plx_pass[0] ? "(ongewijzigd)" : "(nog geen)");
  p->printf("<tr><td class=\"label\">Sheets-interval<br><span style=\"font-size:11px;color:#888;\">ook PIR-telvenster (trig/X min)</span></td>"
    "<td class=\"control\"><input type=\"number\" name=\"sheetsint\" min=\"1\" max=\"60\" value=\"%d\" style=\"width:60px;\"> min</td></tr>", sheets_interval_min);
  // v1.15: login
  p->printf("<tr><td class=\"label\">Login gebruikersnaam<br><span style=\"font-size:11px;color:#888;\">leeg = geen login (zoals voorheen)</span></td>"
    "<td class=\"control\"><input type=\"text\" name=\"auser\" value=\"%s\" maxlength=\"23\" autocomplete=\"off\" style=\"width:160px;\"></td></tr>", auth_user);
  p->printf("<tr><td class=\"label\">Login wachtwoord<br><span style=\"font-size:11px;color:#888;\">leeg laten = niet wijzigen. Enkel instellen op de Wi-Fi van het huis (het formulier gaat onversleuteld)</span></td>"
    "<td class=\"control\"><input type=\"password\" name=\"apass\" value=\"\" maxlength=\"39\" autocomplete=\"new-password\" placeholder=\"%s\" style=\"width:160px;\"></td></tr>",
    auth_pass[0] ? "(ongewijzigd)" : "(nog geen)");
  p->printf("<tr><td class=\"label\">Landingspagina van buitenaf<br><span style=\"font-size:11px;color:#888;\">op de Wi-Fi van het huis is ze altijd open</span></td>"
    "<td class=\"control\"><select name=\"aext\"><option value=\"0\"%s>login vragen</option><option value=\"1\"%s>open</option></select></td></tr>",
    auth_ext_open ? "" : " selected", auth_ext_open ? " selected" : "");
  p->printf("<tr><td class=\"label\">MAC-adres</td><td class=\"value\">%s</td></tr>", mac_address);
  p->print("</table>");

  p->print("<div class=\"group-title\">Pixel-namen</div><table>");
  for (int i = 0; i < pixels_num; i++) {
    p->printf("<tr><td class=\"label\">Pixel %d%s</td><td class=\"control\"><input type=\"text\" name=\"pnick%d\" value=\"%s\" maxlength=\"31\"></td></tr>",
      i, i == 0 ? " (MOV1)" : "", i, pixel_nicknames[i]);
    p->printf("<tr><td class=\"label\">&nbsp;&nbsp;Shelly's (ip:naam,ip:naam)<br><span style=\"font-size:11px;color:#888;\">Edimax: E voor het ip</span></td>"
      "<td class=\"control\"><input type=\"text\" name=\"pshelly%d\" value=\"%s\" maxlength=\"%d\" "
      "placeholder=\"192.168.0.50:Keuken\" style=\"width:95%%;\"></td></tr>",
      i, shelly_cfg[i], SHELLY_CFG_LEN - 1);
    if (i > 0) p->printf("<tr><td class=\"label\">&nbsp;&nbsp;Automatisch uit na<br><span style=\"font-size:11px;color:#888;\">0 = nooit</span></td>"   // v1.30
      "<td class=\"control\"><input type=\"number\" name=\"poff%d\" min=\"0\" max=\"%d\" value=\"%d\" style=\"width:60px;\"> min</td></tr>",
      i, PIXEL_OFF_MAX, pixel_off_min[i]);
  }
  p->print("</table>");

  p->print("<div class=\"group-title\">Sensoren (DS18B20)</div><table>");
  p->printf("<tr><td class=\"label\">DS18B20 geregistreerd</td><td class=\"control\">%d</td></tr>", ds_count);
  // v1.23: per sensor adres (zoals in het configbestand), temperatuur en status. Naam en rollen horen bij het adres.
  for (int i = 0; i < ds_count; i++) {
    char hex[17];
    for (int j = 0; j < 8; j++) snprintf(hex + 2 * j, 3, "%02X", ds_addrs[i][j]);
    bool dead = ds_fail_streak[i] >= DS_FAIL_THRESHOLD;
    p->printf("<tr><td class=\"label\">Sensor %d<br><span style=\"font-size:11px;color:#888;font-family:monospace;\">%s</span><br>"
      "<span style=\"font-size:12px;color:%s;\">%s</span></td>"
      "<td class=\"control\"><input type=\"text\" name=\"dsnick%d\" value=\"%s\" maxlength=\"47\">",
      i + 1, hex, dead ? "#c00" : "#080", dead ? "geen antwoord" : "", i, ds_nicknames[i]);
    if (!dead) p->printf("<div style=\"font-size:12px;color:#555;\">%.1f &deg;C</div>", temp_ds_arr[i]);
    else if (i != ds_primary)
      p->printf("<div style=\"font-size:12px;\"><a href=\"/ds_forget?i=%d\" onclick=\"return confirm('Sensor %d vergeten? De nummers erboven schuiven op, namen en rollen gaan mee.')\">vergeten</a></div>", i, i + 1);
    else p->print("<div style=\"font-size:12px;color:#c00;\">kamersensor: kies eerst een andere om te vergeten</div>");
    p->print("</td></tr>");
  }
  p->print("<tr><td colspan=\"2\" style=\"font-size:12px;color:#777;\">Welke is welke? Warm één sensor in je hand op en kijk welke temperatuur stijgt "
    "(pagina herladen), of vergelijk het adres met het configbestand.</td></tr>");
  if (ds_count > 0) {
    p->print("<tr><td class=\"label\">Primaire sensor (kamer)</td><td class=\"control\"><select name=\"dsprimary\">");
    for (int i = 0; i < ds_count; i++) {
      p->printf("<option value=\"%d\"%s>%s</option>", i, i == ds_primary ? " selected" : "", ds_nicknames[i]);
    }
    p->print("</select></td></tr>");
    p->print("<tr><td class=\"label\">Boilersensor<br><span style=\"font-size:11px;color:#888;\">stuurt SWW-relais, apart van kamersensor</span></td><td class=\"control\"><select name=\"dsboiler\">");
    p->printf("<option value=\"-1\"%s>(geen)</option>", ds_boiler < 0 ? " selected" : "");
    for (int i = 0; i < ds_count; i++) {
      p->printf("<option value=\"%d\"%s>%s</option>", i, i == ds_boiler ? " selected" : "", ds_nicknames[i]);
    }
    p->print("</select></td></tr>");
    // v1.4: extra rollen, enkel monitoring/logging (sturen niets)
    const char* rlabel[3] = {"Kelder", "CV-aanvoer", "SWW-aanvoer"};   // v1.22
    const char* rname[3]  = {"dscellar", "dspump", "dsreturn"};
    int rcur[3] = {ds_cellar, ds_pump, ds_return};
    for (int r = 0; r < 3; r++) {
      p->printf("<tr><td class=\"label\">%s sensor<br><span style=\"font-size:11px;color:#888;\">enkel meten/loggen</span></td><td class=\"control\"><select name=\"%s\">", rlabel[r], rname[r]);
      p->printf("<option value=\"-1\"%s>(geen)</option>", rcur[r] < 0 ? " selected" : "");
      for (int i = 0; i < ds_count; i++) {
        p->printf("<option value=\"%d\"%s>%s</option>", i, i == rcur[r] ? " selected" : "", ds_nicknames[i]);
      }
      p->print("</select></td></tr>");
    }
  }
  p->print("</table>"
    "<a class=\"btn\" href=\"/rescan_ds\">Herscan DS18B20-bus</a>"
    "<p style=\"font-size:12px;color:#777;\">Herscan navigeert direct weg — sla eerst eventuele wijzigingen hierboven op. "
    "Bekende sensoren houden hun nummer, naam en rol; nieuwe komen achteraan.</p>"
    "<button type=\"submit\">Opslaan &amp; herstart</button>"
    "</form>");

  // v1.16: config bewaren
  p->print("<div class=\"group-title\">Configuratie bewaren</div>"
    "<p style=\"font-size:13px;color:#555;\">Alle instellingen met uitleg, in de volgorde van deze pagina (wachtwoorden als ***). "
    "Na elke wijziging hier: downloaden en bewaren, voor als de controller ooit vervangen moet worden.</p>"
    "<a class=\"btn\" id=\"cfgview\" href=\"/config.json\" target=\"_blank\">Bekijken</a> "
    "<a class=\"btn\" id=\"cfgdl\" href=\"/config.json?dl=1\">Downloaden</a>"
    // v1.17: terugzetten. De browser leest het bestand, toont een voorbeeld en stuurt "sleutel<TAB>waarde"-regels.
    "<p style=\"font-size:13px;color:#555;margin-top:14px;\"><b>Terugzetten</b> (bv. op een nieuwe controller): kies een configbestand, "
    "controleer het voorbeeld en bevestig. Wachtwoorden en Wi-Fi-naam worden niet overschreven; DS18B20-namen en -rollen gaan via hun adres naar de juiste sensor. Daarna herstart de controller.</p>"
    "<input type=\"file\" id=\"cfgfile\" accept=\".json,application/json\">"
    "<div id=\"cfgprev\" style=\"font-size:12px;margin-top:8px;\"></div>"
    "<script>(function(){var f=document.getElementById('cfgfile'),pv=document.getElementById('cfgprev'),lines='';"
    "function esc(t){return String(t).replace(/[&<>]/g,function(c){return{'&':'&amp;','<':'&lt;','>':'&gt;'}[c];});}"
    "f.onchange=function(){var fl=f.files[0];if(!fl)return;var rd=new FileReader();rd.onload=function(){var j;"
    "try{j=JSON.parse(rd.result);}catch(e){pv.innerHTML='<b style=\"color:#c00\">Geen geldig configbestand.</b>';return;}"
    "if(!j||!j.nvs){pv.innerHTML='<b style=\"color:#c00\">Geen geldig configbestand (geen nvs).</b>';return;}"
    "var cur=document.title.replace(/ - Settings$/,''),h='',n=0;lines='';"
    "if(j.room&&j.room!==cur)h+='<p style=\"color:#c60\"><b>Let op:</b> bestand van \"'+esc(j.room)+'\", deze controller heet \"'+esc(cur)+'\".</p>';"
    "h+='<p>Bestand: '+esc(j.room||'?')+', firmware '+esc(j.version||'?')+', '+esc(j.date||'?')+'</p><table style=\"width:100%\">';"
    "for(var k in j.nvs){var e=j.nvs[k],v=(e&&typeof e==='object'&&'value' in e)?e.value:e;if(v===null||v===undefined)continue;"
    "var sv=String(v).replace(/[\\t\\r\\n]/g,' ');lines+=k+'\\t'+sv+'\\n';n++;"
    "h+='<tr><td>'+esc((e&&e.label)||k)+'</td><td>'+esc(sv)+'</td></tr>';}"
    "h+='</table><button type=\"button\" id=\"cfggo\" style=\"margin-top:8px;\">Deze '+n+' instellingen terugzetten</button>';"
    "pv.innerHTML=h;document.getElementById('cfggo').onclick=function(){if(!confirm('Instellingen overschrijven en herstarten?'))return;"
    "var b=this;b.disabled=true;b.textContent='Bezig...';"
    "fetch('/config_restore',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'cfg='+encodeURIComponent(lines)})"
    ".then(function(r){return r.text();}).then(function(t){pv.innerHTML='<p><b>'+esc(t)+'</b></p>';setTimeout(function(){location.reload();},20000);})"
    ".catch(function(){pv.innerHTML='<b style=\"color:#c00\">Terugzetten mislukt.</b>';});};};rd.readAsText(fl);};})();</script>"
    "<script>(function(){var d=new Date();var s=d.getFullYear()+'-'+('0'+(d.getMonth()+1)).slice(-2)+'-'+('0'+d.getDate()).slice(-2);"
    "document.getElementById('cfgview').href='/config.json?d='+s;document.getElementById('cfgdl').href='/config.json?dl=1&d='+s;})();</script>");

  p->print("<div class=\"group-title\">Crash-log</div><table>");
  p->printf("<tr><td class=\"label\">Aantal geregistreerd</td><td class=\"value\">%u</td></tr>", (unsigned)getCrashCount());
  p->print("</table><a class=\"btn\" href=\"/clear_crash_log\">Wis crash-log</a>");

  p->print("<div class=\"group-title\">Factory reset</div>"
    "<p style=\"font-size:13px;color:#555;\">Wist alle instellingen (Wi-Fi, room-naam, static IP) en herstart.</p>"
    "<a class=\"btn danger\" href=\"/factory_reset\" onclick=\"return confirm('Zeker? Alle instellingen worden gewist.');\">Factory reset</a>");

  p->print("</div></div></body></html>");
  request->send(p);
}

void handleSaveSettings(AsyncWebServerRequest *request) {
  setStage(STG_SET);
  preferences.begin("sjalay-cfg", false);
  if (request->hasParam("rid")) {
    String v = request->getParam("rid")->value();
    if (v.length() > 0) preferences.putString(NVS_ROOM_ID, v);
  }
  if (request->hasParam("ssid")) {
    String v = request->getParam("ssid")->value();
    if (v.length() > 0) preferences.putString(NVS_WIFI_SSID, v);
  }
  if (request->hasParam("pass")) {
    String v = request->getParam("pass")->value();
    if (v.length() > 0) preferences.putString(NVS_WIFI_PASS, v);
  }
  if (request->hasParam("ip")) {
    String v = request->getParam("ip")->value();
    preferences.putString(NVS_STATIC_IP, v.length() > 0 ? v : String("192.168.xx.xx"));
  }
  if (request->hasParam("mdns")) {
    String v = request->getParam("mdns")->value();
    sanitizeMdnsName(v);  // altijd geldig na sanitize (terugval "sjalay" bij lege/ongeldige invoer)
    preferences.putString("mdns_name", v);
  }
  if (request->hasParam("dew")) {
    dew_margin = request->getParam("dew")->value().toFloat();
    dew_margin = constrain(dew_margin, -10.0f, 10.0f);
    preferences.putFloat("dew_margin", dew_margin);
  }
  if (request->hasParam("fheat")) {   // v1.12
    feat_heat = (request->getParam("fheat")->value().toInt() != 0);
    preferences.putBool("f_heat", feat_heat);
  }
  if (request->hasParam("fsww")) {    // v1.12
    feat_sww = (request->getParam("fsww")->value().toInt() != 0);
    preferences.putBool("f_sww", feat_sww);
  }
  if (request->hasParam("dewen")) {   // v1.5
    dew_enabled = (request->getParam("dewen")->value().toInt() != 0);
    preferences.putBool("dew_en", dew_enabled);
  }
  if (request->hasParam("hystcv")) {
    hyst_cv = constrain(request->getParam("hystcv")->value().toFloat(), 0.2f, 5.0f);
    preferences.putFloat("hyst_cv", hyst_cv);
  }
  if (request->hasParam("hystsww")) {
    hyst_sww = constrain(request->getParam("hystsww")->value().toFloat(), 0.5f, 15.0f);
    preferences.putFloat("hyst_sww", hyst_sww);
  }
  if (request->hasParam("hmin")) {   // v1.8
    heat_min = constrain(request->getParam("hmin")->value().toInt(), 2, 25);
    preferences.putInt("heat_min", heat_min);
    if (heating_setpoint < heat_min) { heating_setpoint = heat_min; preferences.putInt("heat_sp", heating_setpoint); }
  }
  if (request->hasParam("bmin")) {   // v1.8
    sww_min = constrain(request->getParam("bmin")->value().toInt(), 3, 50);
    preferences.putInt("sww_min", sww_min);
    if (boiler_setpoint < sww_min) { boiler_setpoint = sww_min; preferences.putInt("boiler_sp", boiler_setpoint); }
  }
  if (request->hasParam("ldrdark")) {
    LDR_DARK_THRESHOLD = constrain(request->getParam("ldrdark")->value().toInt(), 0, 100);
    preferences.putInt("ldr_dk2", LDR_DARK_THRESHOLD);   // v1.7
  }
  if (request->hasParam("gas")) {
    String v = request->getParam("gas")->value();
    strlcpy(gas_url, v.c_str(), sizeof(gas_url));
    preferences.putString("gas_url", v);
  }
  if (request->hasParam("p1ip")) {   // v1.14
    String v = request->getParam("p1ip")->value();
    v.trim();
    strlcpy(p1_ip, v.c_str(), sizeof(p1_ip));
    preferences.putString("p1_ip", p1_ip);
    p1_status = p1_ip[0] ? 1 : 2; p1_last_ok = 0; p1_last_try = 0;
  }
  if (request->hasParam("hvia")) {   // v1.18
    heat_via = constrain((int)request->getParam("hvia")->value().toInt(), 0, 1);
    preferences.putInt("heat_via", heat_via);
  }
  if (request->hasParam("plxip")) {
    String v = request->getParam("plxip")->value(); v.trim();
    strlcpy(plx_ip, v.c_str(), sizeof(plx_ip));
    preferences.putString("plx_ip", plx_ip);
    plx_last_ok = 0; plx_next_at = 0; plx_res = plx_ip[0] ? 1 : 2;
  }
  if (request->hasParam("plxuser")) {
    String v = request->getParam("plxuser")->value(); v.trim();
    strlcpy(plx_user, v.c_str(), sizeof(plx_user));
    preferences.putString("plx_user", plx_user);
  }
  if (request->hasParam("plxpass")) {
    String v = request->getParam("plxpass")->value();
    if (v.length() > 0) { strlcpy(plx_pass, v.c_str(), sizeof(plx_pass)); preferences.putString("plx_pass", plx_pass); plx_next_at = 0; }
  }
  if (request->hasParam("auser")) {   // v1.15
    String v = request->getParam("auser")->value(); v.trim();
    strlcpy(auth_user, v.c_str(), sizeof(auth_user));
    preferences.putString("au_user", auth_user);
  }
  if (request->hasParam("apass")) {
    String v = request->getParam("apass")->value();
    if (v.length() > 0) { strlcpy(auth_pass, v.c_str(), sizeof(auth_pass)); preferences.putString("au_pass", auth_pass); }
  }
  if (request->hasParam("aext")) {
    auth_ext_open = (request->getParam("aext")->value().toInt() != 0);
    preferences.putBool("au_ext", auth_ext_open);
  }
  if (request->hasParam("sheetsint")) {
    sheets_interval_min = constrain(request->getParam("sheetsint")->value().toInt(), 1, 60);
    preferences.putInt("sheets_min", sheets_interval_min);
  }
  if (request->hasParam("pnum")) {
    int newnum = constrain(request->getParam("pnum")->value().toInt(), 1, MAX_PIXELS);
    preferences.putInt("pixels_num", newnum);
  }
  for (int i = 0; i < pixels_num; i++) {
    char pname[16]; snprintf(pname, sizeof(pname), "pnick%d", i);
    if (request->hasParam(pname)) {
      String v = request->getParam(pname)->value();
      if (v.length() > 0) {
        char nkey[24]; snprintf(nkey, sizeof(nkey), "pixel_nick_%d", i);
        preferences.putString(nkey, v);
      }
    }
    // Shelly-veld mag wél leeggemaakt worden (dat betekent: geen koppeling meer) -> altijd opslaan als aanwezig.
    char sname[16]; snprintf(sname, sizeof(sname), "pshelly%d", i);
    if (request->hasParam(sname)) {
      String v = request->getParam(sname)->value();
      char skey[16]; snprintf(skey, sizeof(skey), "shelly_%d", i);
      preferences.putString(skey, v);
    }
    char fname[16]; snprintf(fname, sizeof(fname), "poff%d", i);   // v1.30
    if (i > 0 && request->hasParam(fname)) {
      char fkey[16]; snprintf(fkey, sizeof(fkey), "poff_%d", i);
      preferences.putInt(fkey, constrain(request->getParam(fname)->value().toInt(), 0, PIXEL_OFF_MAX));
    }
  }
  for (int i = 0; i < ds_count; i++) {
    char dname[16]; snprintf(dname, sizeof(dname), "dsnick%d", i);
    if (request->hasParam(dname)) {
      String v = request->getParam(dname)->value();
      if (v.length() > 0) {
        char nkey[16]; snprintf(nkey, sizeof(nkey), "ds_nick_%d", i);
        preferences.putString(nkey, v);
      }
    }
  }
  if (request->hasParam("dsprimary") && ds_count > 0) {
    int p = constrain(request->getParam("dsprimary")->value().toInt(), 0, ds_count - 1);
    preferences.putInt("ds_primary", p);
  }
  if (request->hasParam("dsboiler") && ds_count > 0) {
    int b = request->getParam("dsboiler")->value().toInt();
    b = (b < 0) ? -1 : constrain(b, 0, ds_count - 1);
    preferences.putInt("ds_boiler", b);
  }
  { // v1.4: extra rollen
    const char* pname[3] = {"dscellar", "dspump", "dsreturn"};
    const char* nkey3[3] = {"ds_cellar", "ds_pump", "ds_return"};
    for (int r = 0; r < 3; r++) {
      if (request->hasParam(pname[r]) && ds_count > 0) {
        int v = request->getParam(pname[r])->value().toInt();
        v = (v < 0) ? -1 : constrain(v, 0, ds_count - 1);
        preferences.putInt(nkey3[r], v);
      }
    }
  }
  preferences.end();
  request->send(200, "text/html",
    "<html><body style='font-family:Arial;text-align:center;padding-top:40px;'>"
    "<h3>Opgeslagen. Herstart...</h3></body></html>");
  delay(300);
  burnSave();   // v1.19
  ESP.restart();
}

void handleFactoryReset(AsyncWebServerRequest *request) {
  request->send(200, "text/html",
    "<html><body style='font-family:Arial;text-align:center;padding-top:40px;'>"
    "<h3>Factory reset... herstart</h3></body></html>");
  delay(300);
  factoryResetAndReboot();
}

void handleRescanDS(AsyncWebServerRequest *request) {
  scanDS18B20();
  request->redirect("/settings");
}

// v1.23: /ds_forget?i=n (admin)
void handleDsForget(AsyncWebServerRequest *request) {
  int n = request->hasParam("i") ? request->getParam("i")->value().toInt() : -1;
  if (n < 0 || n >= ds_count || ds_fail_streak[n] < DS_FAIL_THRESHOLD || !dsForget(n)) {
    request->send(400, "text/plain", "Niet vergeten: enkel een sensor die niet antwoordt en geen kamersensor is.");
    return;
  }
  request->redirect("/settings");
}

void handleToggleHeatingAuto(AsyncWebServerRequest *request) {
  heating_auto = !heating_auto;
  preferences.begin("sjalay-cfg", false);
  preferences.putBool("heat_auto", heating_auto);
  preferences.end();
  updateHeatingLogic();  // relais onmiddellijk aanpassen, niet wachten op volgende cyclus
  request->send(200, "text/plain", "OK");
}

void handleToggleRelayManual(AsyncWebServerRequest *request) {
  relay_manual = !relay_manual;
  preferences.begin("sjalay-cfg", false);
  preferences.putBool("relay_man", relay_manual);
  preferences.end();
  updateHeatingLogic();  // relais onmiddellijk schakelen
  request->send(200, "text/plain", "OK");
}

void handleSetSetpoint(AsyncWebServerRequest *request) {
  if (request->hasParam("value")) {
    heating_setpoint = constrain(request->getParam("value")->value().toInt(), heat_min, 30);
    preferences.begin("sjalay-cfg", false);
    preferences.putInt("heat_sp", heating_setpoint);
    preferences.end();
    if (plxActive()) {   // v1.18: naar de Proliphix sturen (in loop()); minstens 5 °C
      plx_pend_sp10 = max(plxC2F10((float)heating_setpoint), 410);
      plx_pend_sched = false;
      plx_pend_tries = 0;
      effective_setpoint = heating_setpoint;   // meteen tonen; de controle-lezing bevestigt
      plx_next_at = 0;
    } else updateHeatingLogic();
  }
  request->send(200, "text/plain", "OK");
}

// v1.18c: details van de Proliphix opnieuw lezen (knop Vernieuwen op /advanced)
void handlePlxDetails(AsyncWebServerRequest *request) {
  if (plxActive()) { plx_det_req = true; plx_next_at = 0; }
  request->send(200, "text/plain", "OK");
}

// v1.18: Proliphix terug naar zijn eigen schema (override/hold opheffen)
void handlePlxSchedule(AsyncWebServerRequest *request) {
  if (plxActive()) { plx_pend_sp10 = 0; plx_pend_hold = false; plx_pend_sched = true; plx_pend_tries = 0; plx_next_at = 0; }
  request->send(200, "text/plain", "OK");
}

// v1.18d: Hold (vast setpoint, schema uit tot "terug naar schema")
void handlePlxHold(AsyncWebServerRequest *request) {
  if (plxActive()) { plx_pend_sched = false; plx_pend_hold = true; plx_pend_tries = 0; plx_next_at = 0; }
  request->send(200, "text/plain", "OK");
}

// v1.18d: alarmen van de Proliphix wissen (komen meteen terug als de oorzaak er nog is)
void handlePlxAlarmClear(AsyncWebServerRequest *request) {
  if (plxActive()) { plx_pend_clear = true; plx_pend_tries = 0; plx_next_at = 0; }
  request->send(200, "text/plain", "OK");
}

// v1.21: verbruik lampen op 0 (?t = lokale tijd van de browser)
void handleLampReset(AsyncWebServerRequest *request) {
  long t = request->hasParam("t") ? request->getParam("t")->value().toInt() : 0;
  lamp_reset_req = (t > 1700000000L) ? t : 0;
  request->send(200, "text/plain", "OK");
}

// v1.19: branduren-teller op 0 (?t = lokale tijd van de browser, s sinds 1970)
void handleBurnReset(AsyncWebServerRequest *request) {
  long t = request->hasParam("t") ? request->getParam("t")->value().toInt() : 0;
  burn_reset_req = (t > 1700000000L) ? t : 0;
  request->send(200, "text/plain", "OK");
}

// v1.18e: dagnummer (dagen sinds 1/1/1970) voor datumrekenen
static long plxDays(int y, int m, int d) {
  y -= m <= 2; long era = (y >= 0 ? y : y - 399) / 400; long yoe = y - era * 400;
  long doy = (153L * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097L + doe - 719468L;
}
// v1.18e: verhuurperiode toevoegen. ?d=JJJJ-MM-DD &n=dagen (1-240) &c=dagtype (1 In, 2 Out, 3 Away)
void handlePlxSdAdd(AsyncWebServerRequest *request) {
  if (!plxActive()) { request->send(400, "text/plain", "geen Proliphix"); return; }
  if (plx_sd_at == 0) { request->send(409, "text/plain", "verhuurperiodes nog niet ingelezen, even wachten"); return; }
  if (plx_pend_sd_slot != 0) { request->send(409, "text/plain", "vorige opdracht loopt nog, even wachten"); return; }
  if (!request->hasParam("d") || !request->hasParam("n") || !request->hasParam("c")) { request->send(400, "text/plain", "datum, dagen en dagtype nodig"); return; }
  String ds = request->getParam("d")->value();
  int y = ds.substring(0, 4).toInt(), m = ds.substring(5, 7).toInt(), d = ds.substring(8, 10).toInt();
  int n = request->getParam("n")->value().toInt(), c = request->getParam("c")->value().toInt();
  if (y < 2024 || y > 2099 || m < 1 || m > 12 || d < 1 || d > 31) { request->send(400, "text/plain", "ongeldige datum"); return; }
  if (n < 1 || n > 240) { request->send(400, "text/plain", "aantal dagen: 1 tot 240"); return; }
  if (c < 1 || c > 3) { request->send(400, "text/plain", "ongeldig dagtype"); return; }
  long a0 = plxDays(y, m, d), a1 = a0 + n - 1;
  int freeSlot = 0;
  for (int i = 0; i < 20; i++) {
    int16_t *v = plx_sd[i];
    bool used = v[0] || v[1] || v[2] || v[3] || v[4];
    if (!used) { if (!freeSlot) freeSlot = i + 1; continue; }
    if (v[1] == 0 || v[2] == 0) continue;   // "elke maand/elk jaar": niet controleerbaar
    long b0 = plxDays(v[2], v[1], v[0]), b1 = b0 + (v[3] > 0 ? v[3] : 1) - 1;
    if (a0 <= b1 && b0 <= a1) {
      char msg[64]; snprintf(msg, sizeof(msg), "overlapt met vakje %d (%02d/%02d/%04d, %d dagen)", i + 1, v[0], v[1], v[2], v[3]);
      request->send(409, "text/plain", msg); return;
    }
  }
  if (!freeSlot) { request->send(409, "text/plain", "alle 20 vakjes zijn bezet"); return; }
  plx_pend_sd_vals[0] = d; plx_pend_sd_vals[1] = m; plx_pend_sd_vals[2] = y; plx_pend_sd_vals[3] = n; plx_pend_sd_vals[4] = c;
  plx_pend_sd_slot = freeSlot;
  plx_pend_tries = 0; plx_next_at = 0;
  char msg[40]; snprintf(msg, sizeof(msg), "OK: vakje %d", freeSlot);
  request->send(200, "text/plain", msg);
}
// v1.18e: verhuurperiode verwijderen (?k=1..20 -> alle velden 0)
void handlePlxSdDel(AsyncWebServerRequest *request) {
  if (!plxActive() || !request->hasParam("k")) { request->send(400, "text/plain", "vakje nodig"); return; }
  if (plx_pend_sd_slot != 0) { request->send(409, "text/plain", "vorige opdracht loopt nog, even wachten"); return; }
  int k = request->getParam("k")->value().toInt();
  if (k < 1 || k > 20) { request->send(400, "text/plain", "ongeldig vakje"); return; }
  for (int f = 0; f < 5; f++) plx_pend_sd_vals[f] = 0;
  plx_pend_sd_slot = k;
  plx_pend_tries = 0; plx_next_at = 0;
  request->send(200, "text/plain", "OK");
}
// v1.18e: branduren-teller op 0
void handlePlxUsage0(AsyncWebServerRequest *request) {
  if (plxActive()) { plx_pend_usage0 = true; plx_pend_tries = 0; plx_next_at = 0; }
  request->send(200, "text/plain", "OK");
}

// v1.18d: klok van de Proliphix zetten. ?t = lokale tijd van de browser in s sinds 1970 (de Proliphix bewaart lokale tijd).
void handlePlxClock(AsyncWebServerRequest *request) {
  if (!plxActive() || !request->hasParam("t")) { request->send(400, "text/plain", "geen tijd"); return; }
  long t = request->getParam("t")->value().toInt();
  if (t < 1700000000L) { request->send(400, "text/plain", "ongeldige tijd"); return; }   // vóór nov 2023: onzin
  plx_pend_clock_ms = millis();
  plx_pend_clock = t;
  plx_pend_tries = 0; plx_next_at = 0;
  request->send(200, "text/plain", "OK");
}

void handleToggleSWWAuto(AsyncWebServerRequest *request) {
  sww_auto = !sww_auto;
  preferences.begin("sjalay-cfg", false);
  preferences.putBool("sww_auto", sww_auto);
  preferences.end();
  updateSWWLogic();  // relais onmiddellijk aanpassen
  request->send(200, "text/plain", "OK");
}

void handleToggleRelay2Manual(AsyncWebServerRequest *request) {
  relay2_manual = !relay2_manual;
  preferences.begin("sjalay-cfg", false);
  preferences.putBool("relay2_man", relay2_manual);
  preferences.end();
  updateSWWLogic();
  request->send(200, "text/plain", "OK");
}

void handleSetBoilerSetpoint(AsyncWebServerRequest *request) {
  if (request->hasParam("value")) {
    boiler_setpoint = constrain(request->getParam("value")->value().toInt(), sww_min, 60);
    preferences.begin("sjalay-cfg", false);
    preferences.putInt("boiler_sp", boiler_setpoint);
    preferences.end();
    updateSWWLogic();
  }
  request->send(200, "text/plain", "OK");
}

void handleTogglePixelMode(AsyncWebServerRequest *request) {
  pixel0_mode = (pixel0_mode == 1) ? 0 : 1;
  preferences.begin("sjalay-cfg", false);
  preferences.putInt("pixel_mode_0", pixel0_mode);
  preferences.end();
  updatePixelLogic();
  request->send(200, "text/plain", "OK");
}

void handleTogglePixel(AsyncWebServerRequest *request) {
  if (request->hasParam("idx")) {
    int idx = request->getParam("idx")->value().toInt();
    if (idx == 0) {
      pixel0_manual_on = !pixel0_manual_on;
      preferences.begin("sjalay-cfg", false);
      preferences.putBool("pixel0_man_on", pixel0_manual_on);
      // Aangeraakt vanop de landingspagina kan pixel 0 nog in AUTO staan -> dan
      // impliciet naar MANUEEL schakelen (op de Advanced-pagina is deze knop
      // sowieso enkel zichtbaar wanneer al MANUEEL, dus geen gedragswijziging daar).
      if (pixel0_mode != 1) {
        pixel0_mode = 1;
        preferences.putInt("pixel_mode_0", pixel0_mode);
      }
      preferences.end();
      updatePixelLogic();
    } else if (idx >= 1 && idx < pixels_num) {
      pixel_on[idx] = !pixel_on[idx];
      preferences.begin("sjalay-cfg", false);
      char okey[24]; snprintf(okey, sizeof(okey), "pixel_on_%d", idx);
      preferences.putBool(okey, pixel_on[idx]);
      preferences.end();
      updatePixelLogic();
    }
  }
  request->send(200, "text/plain", "OK");
}

void handleSetColor(AsyncWebServerRequest *request) {
  if (request->hasParam("r")) neo_r = constrain(request->getParam("r")->value().toInt(), 0, 255);
  if (request->hasParam("g")) neo_g = constrain(request->getParam("g")->value().toInt(), 0, 255);
  if (request->hasParam("b")) neo_b = constrain(request->getParam("b")->value().toInt(), 0, 255);
  preferences.begin("sjalay-cfg", false);
  preferences.putUChar("neo_r", neo_r);
  preferences.putUChar("neo_g", neo_g);
  preferences.putUChar("neo_b", neo_b);
  preferences.end();
  updatePixelLogic();
  request->send(200, "text/plain", "OK");
}

void handleSetFadeDuration(AsyncWebServerRequest *request) {
  if (request->hasParam("value")) {
    fade_duration = constrain(request->getParam("value")->value().toInt(), 1, 10);
    preferences.begin("sjalay-cfg", false);
    preferences.putInt("fade_duration", fade_duration);
    preferences.end();
    updateFadeInterval();
  }
  request->send(200, "text/plain", "OK");
}

void handleSetLightOnMin(AsyncWebServerRequest *request) {
  if (request->hasParam("value")) {
    light_on_min = constrain(request->getParam("value")->value().toInt(), 0, 30);
    preferences.begin("sjalay-cfg", false);
    preferences.putInt("light_on_min", light_on_min);
    preferences.end();
  }
  request->send(200, "text/plain", "OK");
}

void handleToggleBed(AsyncWebServerRequest *request) {
  bed = !bed;
  preferences.begin("sjalay-cfg", false);
  preferences.putBool("bed_state", bed);
  preferences.end();
  updatePixelLogic();
  request->send(200, "text/plain", "OK");
}

void handleDhtReset(AsyncWebServerRequest *request) {   // v1.5: handmatige DHT22 power cycle
  dhtpc_manual = true;
  request->redirect("/advanced");
}

void handleClearCrashLog(AsyncWebServerRequest *request) {
  Preferences crashPrefs;
  crashPrefs.begin("crash-log", false);
  crashPrefs.clear();
  crashPrefs.end();
  request->redirect("/settings");
}

// ============== WEB-UI: OTA ==============
void handleOtaPage(AsyncWebServerRequest *request) {
  AsyncResponseStream *p = request->beginResponseStream("text/html; charset=utf-8");
  p->print("<!DOCTYPE html><html><head><meta charset='utf-8'>"
            "<meta name='viewport' content='width=device-width, initial-scale=1'>"
            "<title>");
  p->print(room_id); p->print(" - OTA</title>");   // v1.14c
  writeSharedCSS(p);
  p->print("</head><body>");
  writeHeader(p);
  p->print("<div class=\"container\">");
  writeSidebar(p, "ota");
  p->print("<div class=\"main\">");
  // v1.13: upload met voortgangsbalk en automatisch "terug online" (zie changelog)
  p->printf("<div class=\"group-title\">Firmware update (.bin)</div>"
    "<p style=\"font-size:13px;color:#555;\">Nu actief: <b>v%s</b> &middot; uptime %lu s</p>"
    "<input type=\"file\" id=\"otaf\" accept=\".bin\"><br><br>"
    "<button type=\"button\" id=\"otab\" onclick=\"otaUp()\">Upload &amp; flash</button>"
    "<div style=\"max-width:420px;height:18px;background:#eee;border-radius:9px;margin:14px 0 6px 0;overflow:hidden;\">"
    "<div id=\"otafill\" style=\"height:100%%;width:0;background:#369;\"></div></div>"
    "<p id=\"otamsg\" style=\"font-size:14px;\">Kies een .bin-bestand. Na een geslaagde upload herstart de controller vanzelf; "
    "deze pagina meldt wanneer hij terug is.</p>",
    VH_VERSION, (millis() - boot_millis) / 1000UL);
  p->print(R"JS(<script>
var OLDV=")JS" VH_VERSION R"JS(";
function m(t){document.getElementById('otamsg').innerHTML=t;}
function otaUp(){
  var f=document.getElementById('otaf').files[0];
  if(!f){m('Kies eerst een .bin-bestand.');return;}
  document.getElementById('otab').disabled=true;
  var fd=new FormData();fd.append('update',f,f.name);
  var x=new XMLHttpRequest();
  x.upload.onprogress=function(e){if(e.lengthComputable){var p=Math.round(e.loaded*100/e.total);
    document.getElementById('otafill').style.width=p+'%';
    m('Uploaden: <b>'+p+'%</b> ('+Math.round(e.loaded/1024)+' van '+Math.round(e.total/1024)+' KB)');}};
  x.onload=function(){
    if(x.status==200&&x.responseText.indexOf('Update OK')>=0){m('Upload geslaagd. Controller herstart...');wacht(true);}
    else{document.getElementById('otab').disabled=false;m(x.responseText.replace(/<a[^>]*>.*?<\/a>/g,''));}};
  x.onerror=function(){m('Verbinding verbroken tijdens of na de upload. Even nagaan of de controller herstart...');wacht(false);};
  x.open('POST','/update');x.send(fd);
}
function wacht(ok){
  var t0=Date.now();
  var iv=setInterval(function(){
    var s=Math.round((Date.now()-t0)/1000);
    if(s>180){clearInterval(iv);m('Na 3 minuten nog geen antwoord. Over 4G kan het langer duren: probeer straks <a href="/advanced">/advanced</a>.');return;}
    fetch('/ver?'+Date.now(),{cache:'no-store'}).then(function(r){return r.text();}).then(function(t){
      var p=t.split('|'),v=p[0],up=+p[1];
      if(up<s+15){clearInterval(iv);document.getElementById('otafill').style.width='100%';
        m('&#9989; <b>Terug online</b>: firmware v'+v+' (na '+s+' s)'+(v===OLDV?' &mdash; let op: zelfde versie als voordien':'')+'. Even geduld, naar Status...');
        setTimeout(function(){location.href='/advanced';},3000);}
      else if(s>30){clearInterval(iv);document.getElementById('otab').disabled=false;
        m('&#10060; Controller herstartte niet en draait nog v'+v+': de update is niet gelukt. Probeer opnieuw.');}
      else m('Controller herstart... '+s+' s');
    }).catch(function(){m('Controller herstart... '+s+' s (nog geen antwoord)');});
  },2000);
}
</script>)JS");
  p->print("</div></div></body></html>");
  request->send(p);
}

// ============== SETUP ==============
void setup() {
  Serial.begin(115200);
  releaseUsbPins();   // v1.9: IO12/IO13 vrij voor het shield (IO13 = I2C SDA)
  delay(1500);
  while (Serial.available()) Serial.read();

  // === FAIL-SAFE: beide relais UIT vóór alles verder, incl. vóór Wi-Fi/NVS ===
  // v1.14c: eerst het uitgangsniveau op "rust" zetten, pas daarna de pin als uitgang (geen korte puls)
  const int RELAY_IDLE = RELAY_ACTIVE_LOW ? 1 : 0;
  gpio_set_level((gpio_num_t)RELAY_PIN,  RELAY_IDLE);
  gpio_set_level((gpio_num_t)RELAY2_PIN, RELAY_IDLE);
  gpio_set_level((gpio_num_t)RELAY3_PIN, RELAY_IDLE);
  pinMode(RELAY_PIN, OUTPUT);
  setRelay(false);
  pinMode(RELAY2_PIN, OUTPUT);
  setRelay2(false);
  pinMode(RELAY3_PIN, OUTPUT);
  setRelay3(false);   // v1.5: relais 3 onbekrachtigd = DHT22 gevoed
  Serial.println("[RELAIS] Fail-safe: relais 1, 2 en 3 UIT bij boot.");

  printLastCrashOnBoot();

  // v1.4: reset-reden + opstartteller (NVS namespace "diag")
  { const char* rr = resetReasonText();
    bool wd = (strcmp(rr, "INT_WDT") == 0 || strcmp(rr, "TASK_WDT") == 0 || strcmp(rr, "WDT") == 0 || strcmp(rr, "PANIC") == 0);
    if (wd && rtc_magic == RTC_MAGIC && rtc_stage < STG_COUNT)
      snprintf(reset_reason_txt, sizeof(reset_reason_txt), "%s@%s", rr, STAGE_NAMES[rtc_stage]);   // v1.5 broodkruimel
    else
      strlcpy(reset_reason_txt, rr, sizeof(reset_reason_txt));
    rtc_magic = RTC_MAGIC;
    rtc_stage = STG_IDLE; }
  { Preferences diagPrefs;
    diagPrefs.begin("diag", false);
    boot_count = diagPrefs.getUInt("boots", 0) + 1;
    diagPrefs.putUInt("boots", boot_count);
    diagPrefs.end(); }
  Serial.printf("[BOOT] Reset-reden: %s, opstart #%u\n", reset_reason_txt, (unsigned)boot_count);

  Serial.println("Commando's: 'R' = NVS reset (binnen 5s na boot)");
  Serial.println("Type 'R' binnen 5 sec voor NVS reset...");
  unsigned long boot_start = millis();
  while (millis() - boot_start < 5000) {
    if (Serial.available() > 0) {
      char c = Serial.read();
      if (c == 'R' || c == 'r') {
        Serial.println("-> NVS reset!");
        preferences.begin("sjalay-cfg", false);
        preferences.clear();
        preferences.end();
        delay(300);
        ESP.restart();
      }
    }
    delay(10);
  }
  Serial.println("(geen reset)");

  preferences.begin("sjalay-cfg", false);
  bool first_boot = preferences.getString(NVS_ROOM_ID, "").isEmpty();
  if (first_boot) {
    Serial.println("*** EERSTE BOOT — DEFAULTS TOEPASSEN ***");
    preferences.putString(NVS_ROOM_ID, "Sjalay");
    preferences.putString(NVS_WIFI_SSID, "netwerknaam");
    preferences.putString(NVS_WIFI_PASS, "paswoord");
    preferences.putString(NVS_STATIC_IP, "192.168.xx.xx");
    preferences.putString("mdns_name", "sjalay");
    preferences.putUChar("neo_r", 255);
    preferences.putUChar("neo_g", 255);
    preferences.putUChar("neo_b", 255);
    preferences.putInt("pixels_num", 8);
    preferences.putInt("fade_duration", 2);
    preferences.putInt("light_on_min", 0);
    preferences.putInt("pixel_mode_0", 0);
    preferences.putBool("bed_state", false);
  }
  loadConfigFromNVS();
  preferences.end();

  boot_millis = millis();

  // === SENSOR-INIT ===
  pinMode(PIR_MOV1, INPUT_PULLUP);  // 3.3V PIR: beweging = LOW
  pinMode(DHT_PIN, INPUT_PULLUP);   // v1.10: eigen DHT22-uitlezing (geen dht.begin() meer)

  preferences.begin("sjalay-cfg", true);
  int stored_ds_count = preferences.getInt("ds_count", -1);
  preferences.end();
  if (stored_ds_count <= 0) {
    Serial.println("DS18B20: geen sensoren in NVS -> scan uitvoeren...");
    scanDS18B20();
  } else {
    loadDS18B20fromNVS();
    Serial.printf("DS18B20: %d sensor(s) geladen uit NVS\n", ds_count);
  }

  // === POWERPIXELS-INIT ===
  loadPixelConfigFromNVS();
  pixels.updateLength(pixels_num);
  pixels.begin();
  pixels.clear();
  pixels.show();
  initFadeEngine();
  updatePixelLogic();
  Serial.printf("Powerpixels: %d stuks geïnitialiseerd op IO%d\n", pixels_num, PIXEL_PIN);

  updateHeatingLogic();  // pas geladen modus/schakelaar toe op relais 1 (nog steeds fail-safe UIT als niets gezet was)
  updateSWWLogic();      // idem voor relais 2 (SWW-laadpomp)

  WiFi.mode(WIFI_STA);
  IPAddress local_ip;
  if (local_ip.fromString(static_ip_str)) {
    IPAddress gateway = local_ip; gateway[3] = 1;
    IPAddress subnet(255, 255, 255, 0);
    // v1.14d: DNS = router + 8.8.8.8 (met enkel de router als DNS mislukte thuis elke POST met HTTP -1, 26/11)
    WiFi.config(local_ip, gateway, subnet, gateway, DNS_BACKUP);
    static_ip_used = true;
    static_gw = gateway;
    Serial.printf("Static IP: %s (gateway %s, DNS %s + %s)\n", local_ip.toString().c_str(), gateway.toString().c_str(),
                  gateway.toString().c_str(), DNS_BACKUP.toString().c_str());
  } else {
    Serial.println("Geen geldig static IP in NVS -> DHCP");
  }

  Serial.printf("Verbinden met Wi-Fi SSID: %s\n", wifi_ssid);
  WiFi.begin(wifi_ssid, wifi_pass);
  { String t = WiFi.macAddress(); strlcpy(mac_address, t.c_str(), sizeof(mac_address)); }
  Serial.printf("MAC-adres: %s\n", mac_address);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWi-Fi verbonden!");
    Serial.print("IP-adres: "); Serial.println(WiFi.localIP().toString());
    ap_mode_active = false;
    checkStaticDns();   // v1.14d
  } else {
    Serial.println("\nWi-Fi mislukt -> Access Point voor configuratie...");
    // v1.14b: enkel AP. Met WIFI_AP_STA bleef de client het opgeslagen netwerk zoeken en sprong de radio
    // van kanaal, waardoor het AP even wegviel (26/11: verbinding weg tijdens het invullen van /settings).
    WiFi.disconnect(true);
    delay(100);
    WiFi.mode(WIFI_AP);
    // Expliciet alle parameters: ssid, password(NULL=open), channel, ssid_hidden(false), max_connection
    WiFi.softAP(AP_SSID, NULL, 1, 0, 4);
    IPAddress ap_ip(192, 168, 4, 1);
    WiFi.softAPConfig(ap_ip, ap_ip, IPAddress(255, 255, 255, 0));
    Serial.println("=== ACCESS POINT GESTART ===");
    Serial.println("SSID: " AP_SSID " (open)");
    Serial.println("IP: http://192.168.4.1  -> ga naar /settings");
    delay(1000);
    ap_mode_active = true;
    ap_idle_since = millis();
    dnsServer.start(DNS_PORT, "*", ap_ip);
    Serial.println("DNS captive portal actief");
  }

  // === mDNS (Bonjour) — enkel zinvol met een echte Wi-Fi-verbinding, niet in AP-setup-modus ===
  if (!ap_mode_active) {
    if (MDNS.begin(mdns_name)) {
      MDNS.addService("http", "tcp", 80);
      Serial.printf("[mDNS] actief: http://%s.local/\n", mdns_name);
    } else {
      Serial.println("[mDNS] starten mislukt");
    }
  }

  // v1.14c: geen SNTP meer. De klok werd nergens gebruikt (tijdstempel Sheet = Google, klok op de pagina's =
  // browser), en de NTP-opzoeking crashte thuis elke paar minuten: sntp_request -> dns_gethostbyname -> udp_new
  // -> assert "Required to lock TCPIP core functionality" (26/11, Ysermonde-bord op het thuisnetwerk).

  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
  DefaultHeaders::Instance().addHeader("Cache-Control", "no-cache, no-store, must-revalidate, max-age=0");
  DefaultHeaders::Instance().addHeader("Pragma", "no-cache");
  DefaultHeaders::Instance().addHeader("Expires", "-1");

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_USER)) handleLanding(r); });
  server.on("/advanced", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleStatus(r); });
  server.on("/settings", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleSettings(r); });
  server.on("/save_settings", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleSaveSettings(r); });
  server.on("/factory_reset", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleFactoryReset(r); });
  server.on("/clear_crash_log", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleClearCrashLog(r); });
  server.on("/dht_reset", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleDhtReset(r); });
  server.on("/rescan_ds", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleRescanDS(r); });
  server.on("/ds_forget", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleDsForget(r); });   // v1.23
  server.on("/toggle_heating_auto", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleToggleHeatingAuto(r); });
  server.on("/toggle_relay_manual", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleToggleRelayManual(r); });
  server.on("/set_setpoint", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_USER)) handleSetSetpoint(r); });
  server.on("/plx_hold", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handlePlxHold(r); });          // v1.18d
  server.on("/plx_alarm_clear", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handlePlxAlarmClear(r); });   // v1.18d
  server.on("/plx_clock", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handlePlxClock(r); });        // v1.18d
  server.on("/lamp_reset", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleLampReset(r); });   // v1.21
  server.on("/burn_reset", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleBurnReset(r); });   // v1.19
  server.on("/plx_sd_add", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handlePlxSdAdd(r); });       // v1.18e
  server.on("/plx_sd_del", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handlePlxSdDel(r); });       // v1.18e
  server.on("/plx_usage0", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handlePlxUsage0(r); });      // v1.18e
  server.on("/plx_details", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handlePlxDetails(r); });   // v1.18c
  server.on("/plx_schedule", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_USER)) handlePlxSchedule(r); });   // v1.18
  server.on("/toggle_sww_auto", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleToggleSWWAuto(r); });
  server.on("/toggle_relay2_manual", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleToggleRelay2Manual(r); });
  server.on("/set_boiler_setpoint", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_USER)) handleSetBoilerSetpoint(r); });
  server.on("/toggle_pixel_mode", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_USER)) handleTogglePixelMode(r); });
  server.on("/toggle_pixel", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_USER)) handleTogglePixel(r); });
  server.on("/setcolor", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_USER)) handleSetColor(r); });
  server.on("/set_fade_duration", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleSetFadeDuration(r); });
  server.on("/set_light_on_min", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleSetLightOnMin(r); });
  server.on("/toggle_bed", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_USER)) handleToggleBed(r); });
  server.on("/capabilities", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (!authAllowed(request, ACC_ADMIN)) return;   // v1.15
    AsyncResponseStream *p = request->beginResponseStream("application/json");
    p->print("{\"pixels\":[");
    for (int i = 0; i < pixels_num; i++) {
      if (i > 0) p->print(',');
      p->print('"');
      for (int j = 0; pixel_nicknames[i][j] != '\0' && j < 31; j++) {
        if (pixel_nicknames[i][j] == '"') p->print("\\\"");
        else p->print(pixel_nicknames[i][j]);
      }
      p->print('"');
    }
    p->print("]}");
    request->send(p);
  });
  server.on("/json", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (!authAllowed(request, ACC_USER)) return;   // v1.15: de landingspagina leest /json
    request->send(200, "application/json", getJSON());
  });
  server.on("/config.json", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleConfigExport(r); });   // v1.16
  server.on("/config_restore", HTTP_POST, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleConfigRestore(r); });   // v1.17
  server.on("/reboot", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (!authAllowed(request, ACC_ADMIN)) return;   // v1.15
    request->send(200, "text/plain", "Herstart...");
    delay(300);
    burnSave();   // v1.19
    ESP.restart();
  });
  server.on("/update", HTTP_GET, [](AsyncWebServerRequest *r) { if (authAllowed(r, ACC_ADMIN)) handleOtaPage(r); });
  server.on("/ver", HTTP_GET, [](AsyncWebServerRequest *request) {   // v1.13: "versie|uptime_s" voor de OTA-pagina
    char b[32]; snprintf(b, sizeof(b), "%s|%lu", VH_VERSION, (millis() - boot_millis) / 1000UL);
    request->send(200, "text/plain", b);
  });
  server.on("/update", HTTP_POST,
    [](AsyncWebServerRequest *request) {
      if (!authAllowed(request, ACC_ADMIN)) return;   // v1.15 (de upload zelf werd al geweigerd)
      // v1.10: enkel OK als de update echt afgerond is; anders de reden tonen
      bool ok = ota_done && ota_err[0] == 0;
      String body;
      if (ok) {
        body = "<h2>Update OK — herstart over 3 s...</h2>";
        ota_restart_at = millis() + 3000UL;   // v1.10: herstart vanuit loop()
      } else {
        if (ota_err[0] == 0) strlcpy(ota_err, Update.hasError() ? Update.errorString() : "upload onvolledig", sizeof(ota_err));
        body = String("<h2 style='color:#f00'>Update mislukt!</h2><p>Reden: ") + ota_err + "</p><a href='/update'>Terug</a>";
        if (Update.isRunning()) Update.abort();   // v1.10: niet laten vastlopen
      }
      AsyncWebServerResponse *response = request->beginResponse(200, "text/html", body);
      response->addHeader("Connection", "close");
      request->send(response);
    },
    [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
      if (!index) {
        ota_auth_ok = authQuiet(request);   // v1.15: zonder geldige login niets schrijven
        if (!ota_auth_ok) { Serial.println("[OTA] geweigerd: geen geldige login"); return; }
        Serial.printf("[OTA] Start: %s\n", filename.c_str());
        setStage(STG_OTA);
        ota_err[0] = 0;
        ota_done = false;
        if (Update.isRunning()) {            // v1.10: vorige (afgebroken) upload opruimen
          Serial.println("[OTA] vorige update hing nog -> afgebroken");
          Update.abort();
        }
        // v1.18c: enkel de gewone firmware (.ino.bin). Een VOLLEDIG/merged-bestand begint met de bootloader en
        // kan via OTA het bord onopstartbaar maken. Controle op naam en op inhoud: een firmware heeft op byte 32
        // de app-beschrijving (magic 0xABCD5432); de bootloader en de partitietabel niet.
        String fl = filename; fl.toLowerCase();
        if (fl.indexOf("volledig") >= 0 || fl.indexOf("merged") >= 0 || fl.indexOf("bootloader") >= 0 || fl.indexOf("partitions") >= 0) {
          strlcpy(ota_err, "verkeerd bestand: kies het gewone ...ino.bin (niet VOLLEDIG, merged, bootloader of partitions)", sizeof(ota_err));
        } else if (len >= 36 && !(data[0] == 0xE9 && data[32] == 0x32 && data[33] == 0x54 && data[34] == 0xCD && data[35] == 0xAB)) {
          strlcpy(ota_err, "geen firmwarebestand: kies het gewone ...ino.bin", sizeof(ota_err));
        } else if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
          Update.printError(Serial);
          snprintf(ota_err, sizeof(ota_err), "start mislukt: %s", Update.errorString());
        }
        if (ota_err[0]) Serial.printf("[OTA] geweigerd: %s\n", ota_err);
      }
      if (!ota_auth_ok) return;   // v1.15
      if (ota_err[0] == 0 && Update.write(data, len) != len) {
        Update.printError(Serial);
        snprintf(ota_err, sizeof(ota_err), "schrijven mislukt: %s", Update.errorString());
      }
      if (final && ota_err[0] == 0) {
        if (Update.end(true)) { ota_done = true; Serial.printf("[OTA] Klaar: %u bytes\n", (unsigned)(index + len)); }
        else {
          Update.printError(Serial);
          snprintf(ota_err, sizeof(ota_err), "afronden mislukt: %s", Update.errorString());
        }
      }
    });

  // Captive portal redirects (alleen relevant in AP-modus)
  server.on("/hotspot-detect.html", HTTP_GET, [](AsyncWebServerRequest *request) { request->redirect("/settings"); });
  server.on("/generate_204", HTTP_GET, [](AsyncWebServerRequest *request) { request->redirect("/settings"); });
  server.on("/ncsi.txt", HTTP_GET, [](AsyncWebServerRequest *request) { request->redirect("/settings"); });
  server.onNotFound([](AsyncWebServerRequest *request) {
    if (ap_mode_active) request->redirect("/settings");
    else request->send(404, "text/plain", "Not found");
  });

  server.begin();
  Serial.println("Webserver gestart op poort 80.");
}

// ============== LOOP ==============
void loop() {
  if (ota_restart_at && (long)(millis() - ota_restart_at) >= 0) {   // v1.10: herstart na geslaagde OTA
    Serial.println("[OTA] herstart");
    burnSave();   // v1.19
    delay(100);
    ESP.restart();
  }
  setStage(STG_WIFI);
  if (ap_mode_active) {
    dnsServer.processNextRequest();
    // v1.14b: na een stroomonderbreking kan de router later klaar zijn dan de controller. Zit niemand op
    // het setup-AP, dan na 5 min herstarten en de Wi-Fi opnieuw proberen. Met een bezoeker: nooit.
    if (WiFi.softAPgetStationNum() > 0) ap_idle_since = millis();
    else if (wifi_ssid[0] && millis() - ap_idle_since > AP_RETRY_MS) {
      Serial.println("[WiFi] 5 min setup-AP zonder bezoeker -> herstart, Wi-Fi opnieuw proberen");
      burnSave();   // v1.19
      delay(100);
      ESP.restart();
    }
  } else if (WiFi.status() == WL_CONNECTED) {
    // v1.14d: na een herverbinding (vast IP) nakijken of de DNS nog ingesteld is
    static unsigned long last_dns_check = 0;
    if (millis() - last_dns_check > 60000) { last_dns_check = millis(); checkStaticDns(); }
  } else if (WiFi.status() != WL_CONNECTED) {
    static unsigned long last_reconnect_attempt = 0;
    if (millis() - last_reconnect_attempt > 10000) {
      last_reconnect_attempt = millis();
      Serial.println("[WiFi] Verbinding verloren -> reconnect...");
      WiFi.reconnect();
    }
  }

  static unsigned long last_crash_check = 0;
  if (millis() - last_crash_check > 5000) {
    last_crash_check = millis();
    setStage(STG_CRASH);
    checkCrashLog();
  }

  setStage(STG_PIR);

  // PIR continu bewaken (flankdetectie LOW = beweging)
  int mov1_state = digitalRead(PIR_MOV1);
  if (mov1_state == LOW && mov1_prev_state == HIGH) {
    pushEvent(mov1Times, MOV_BUF_SIZE);
    mov1_off_time = millis() + lightOnDuration();
  }
  mov1_prev_state = mov1_state;

  // Powerpixels: logica elke cyclus (voor AUTO-respons), fade-engine elke ~10-500ms
  setStage(STG_PIX);
  updatePixelLogic();
  updateFades();

  // Shelly-koppeling: enkel versturen bij een effectieve aan/uit-wissel van een pixel
  // (rand-detectie, goedkoop elke cyclus; de HTTP-call zelf gebeurt dus zelden).
  setStage(STG_SHELLY);
  pixelAutoOff();   // v1.30
  if (!ap_mode_active) {
    for (int i = 0; i < pixels_num; i++) {
      if (pixel_on[i] != prev_pixel_on[i]) {
        prev_pixel_on[i] = pixel_on[i];
        if (shelly_count[i] > 0) sendShellyForPixel(i, pixel_on[i]);
      }
    }
  }

  // Duty-cyclus verwarming: elke cyclus tijd bijhouden (goedkoop, enkel millis-rekenwerk)
  updateDutyCycle();

  updateDhtPowerCycle();   // v1.5: niet-blokkerende toestandsmachine voor de DHT22-reset

  // Trage sensoren (DHT/DS18B20 blokkeert ~750ms) elke 5s, niet in AP-modus setup-flow
  static unsigned long last_sensor_read = 0;
  if (millis() - last_sensor_read > 5000) {
    last_sensor_read = millis();
    readAllSensors();
    setStage(STG_HEAT);
    updateHeatingLogic();
    setStage(STG_SWW);
    updateSWWLogic();
  }

  pollP1();   // v1.14: HomeWizard P1, elke 10 s (doet niets zonder IP)
  burnTick();       // v1.19: branduren-teller
  lampPoll();       // v1.21: verbruik lampen (Shelly's)
  pollProliphix();   // v1.18: Proliphix, elke 60 s + opdrachten van de webpagina (doet niets zonder IP)

  // Google Sheets: elke 5 min (HTTPS POST blokkeert kort, ~0.5-2s — aanvaardbaar op deze cadans)
  if (!ap_mode_active && millis() - sheets_last_post > sheetsIntervalMs()) {
    postToGoogleSheets();
  }
  setStage(STG_IDLE);
}
