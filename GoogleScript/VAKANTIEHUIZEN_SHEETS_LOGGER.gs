// ============================================================
// VAKANTIEHUIZEN (SJALAY / YSERMONDE) CONTROLLER DATA LOGGER — Google Apps Script v1.10 (14 dec 2026)
// Ontvangt de JSON van de vakantiehuis-controllers (één sketch voor Sjalay en Ysermonde) en logt
// naar ÉÉN Sheet, tabblad "Data", voor alle huizen. Huisfilter: keuzelijst in B1.
// Waarschuwingsmails per huis: vorst (kamer/boiler/kelder), "geen data", Proliphix (Ysermonde).
//
// BEDIENING: menu "Vakantiehuizen" in de Sheet (verschijnt na het herladen van de Sheet):
//   Installeren / herstellen · Testmails sturen · Alarmen wissen · Huislijst herbouwen
// Functies zonder "_" achteraan zijn de enige die je ziet bij Uitvoeren. doPost, onEdit, onOpen en
// uurlijkseControle roept Google zelf aan: die hoef je niet uit te voeren.
//
// Kolommen: tabel COLUMNS hieronder, in dezelfde groepsvolgorde als /json (sketch v1.22+).
// Versiegeschiedenis: docs/VERSIEGESCHIEDENIS.md in de repo VAKANTIEHUIZEN.
//   v1.10: mail "DHT22 uitgevallen" (key B = mislukte lezingen op rij, > 15 min) en "DHT22 meet weer";
//          geen mail meer bij een herstart van de Proliphix (sketch v1.24 telt die in NVS);
//          "Proliphix antwoordt niet" al na 10 min (sketch v1.24).
//   v1.9: nieuwe kolomvolgorde, essentie eerst: verwarming living, andere temperaturen en klimaat, SWW,
//         energie, verlichting, P1-details, diagnose. Hernoemd: Ketelpomp -> CV-aanvoer, Retour -> SWW-aanvoer,
//         DS kamer -> Kamer DS. "DS count" weg (schuift achteraan buiten de tabel, data blijft).
//         Huis staat nu in kolom B, de huisfilter dus in B1. Installeren / herstellen herschikt alles (data blijft).
//   v1.8: kolommen "Vermogen lampen (W)" en "Verbruik lampen (kWh)" in de groep verlichting (keys pw, kwh;
//         sketch v1.21, Shelly-metingen). Installeren / herstellen voegt ze op hun plaats in (data blijft).
//   v1.7: Branduren in uren met 2 decimalen (controllers sturen minuten); oude rijen omgerekend door
//         Installeren / herstellen (of vanzelf bij de eerste POST).
//   v1.6: opkuis (menu, 4 functies), kolom Branduren = key "bu" (eigen teller of Proliphix, sketch v1.19).
//
// ⚠️  NA ELKE UPDATE: Implementeren → Implementaties beheren → potlood (Bewerken) → Versie: "Nieuwe versie"
//   → Implementeren. De URL blijft dan dezelfde. ("Nieuwe implementatie" geeft een nieuwe URL:
//   dan stopt het loggen tot je die URL in /settings van elke controller invult.)
// ============================================================

// ============================================================
// ⚙️  CONFIGURATIE — pas hier aan zonder de rest aan te raken
// ============================================================
const MAX_ROWS    = 50000;  // Maximum aantal datarijen (excl. headers), ALLE huizen samen; oudste rij verdwijnt
                            // (2 huizen om de 5 min ≈ 87 dagen per huis)
const HEADER_ROWS = 2;      // Rij 1 = keuzelijst (B1) + titel (D1), Rij 2 = kolomtitels
const SHEET_NAME  = "Data"; // naam van het tabblad met de logrijen
const FILTER_CELL = "B1";   // keuzelijst huisfilter (boven de kolom "Huis"; v1.9, was C1)
const ROOM_COL    = 2;      // kolom B = Huis (room-naam van de controller; v1.9, was C)
const TITLE       = "VAKANTIEHUIZEN CONTROLLER DATA LOGGER v1.10";
// ============================================================

// null/undefined (ongeldige of ontbrekende meting) -> lege cel; anders de waarde (0 blijft 0)
function blank_(v) {
  return (v === null || v === undefined) ? "" : v;
}

// HomeWizard gas_timestamp: "yymmddhhmmss" (getal of tekst) -> "20yy-mm-dd hh:mm:ss"; tekst met "-" blijft
function gasTime_(v) {
  if (v === null || v === undefined || v === "") return "";
  const s = String(v);
  if (/^\d{12}$/.test(s)) {
    return "20" + s.substr(0, 2) + "-" + s.substr(2, 2) + "-" + s.substr(4, 2) + " " +
           s.substr(6, 2) + ":" + s.substr(8, 2) + ":" + s.substr(10, 2);
  }
  return s;
}

// ------------------------------------------------------------
// KOLOMMEN — één tabel = kopregel, waarde, notatie en breedte.
// val(d, ts) geeft de celwaarde; d = JSON van de controller, ts = tijdstempel.
// ⚠️ Volgorde = kolomvolgorde. Een nieuwe kolom: ACHTERAAN, of op zijn plaats en dan
//    'Installeren / herstellen' (verplaatst de bestaande kolommen mee, data blijft).
// ------------------------------------------------------------
function k_(key) { return function (d) { return blank_(d[key]); }; }
// v1.7: minuten -> uren met 2 decimalen; leeg blijft leeg
function minNaarUur_(v) {
  if (v === null || v === undefined || v === "") return "";
  const n = Number(v);
  return isFinite(n) ? Math.round(n / 60 * 100) / 100 : "";
}

const COLUMNS = [
  // "old" = vroegere kop, zodat herschikKolommen_ de kolom terugvindt na een naamswijziging.
  // v1.9: nieuwe groepsvolgorde (essentie eerst, details daarna), zelfde volgorde als /json (sketch v1.22).

  // ---- 1. Basis ----
  { h: "Tijdstempel",    w: 130, f: "yyyy-mm-dd hh:mm:ss", val: function (d, ts) { return ts; } },              // A
  { h: "Huis",           w: 80,  old: "Kamer", val: function (d) { return d.room || "?"; } },                   // B  room (huisfilter in B1)

  // ---- 2. Verwarming living (essentie) ----
  { h: "Kamer (°C)",     w: 60,  f: "0.0", old: "Temp1 (°C)", val: k_("d") },                                   // C  d kamer, regeling (DS of Proliphix)
  { h: "Kamer DS (°C)",  w: 60, old: "DS kamer (°C)",  f: "0.0", val: k_("dsk") },                              // D  dsk enkel met Proliphix: DS18B20 in de RoomSense (v1.9)
  { h: "Set (°C)",       w: 55,  f: "0.0", val: function (d) { return d.y != null ? d.y : (d.c || 0); } },      // E  y effectief setpoint
  { h: "HEAT",           w: 45,  val: function (d) { return d.b || 0; } },                                      // F  b ketelvraag
  { h: "CV-aanvoer (°C)", w: 65, old: "Ketelpomp (°C)",  f: "0.0", val: k_("F") },                              // G  F aanvoer naar de radiatoren (v1.9)
  { h: "Branduren (u)",  w: 70,  f: "0.00", old: "Branduren (min)", conv: minNaarUur_,                   // H  bu (min) -> uren (v1.7)
    val: function (d) { return minNaarUur_(d.bu != null ? d.bu : d.plx_bu); } },
  { h: "Dew Alert",      w: 55,  val: function (d) { return d.h || 0; } },                                      // I  h

  // ---- 3. Andere temperaturen en klimaat ----
  { h: "Kelder (°C)",    w: 60,  f: "0.0", val: k_("E") },                                                      // J  E
  { h: "DHT22 (°C)",     w: 60,  f: "0.0", old: "Temp2 (°C)", val: k_("e") },                                   // K  e DHT22 rauw
  { h: "Vocht (%)",      w: 50,  f: "0.0", val: k_("f") },                                                      // L  f
  { h: "Dauwpt (°C)",    w: 60,  f: "0.0", val: k_("g") },                                                      // M  g
  { h: "CO2 (ppm)",      w: 60,  f: "0",   val: k_("H") },                                                      // N  H SCD41

  // ---- 4. Sanitair warm water ----
  { h: "Boiler (°C)",    w: 60,  f: "0.0", val: k_("k") },                                                      // O  k
  { h: "SWW Set (°C)",   w: 65,  val: function (d) { return d.j || 0; } },                                      // P  j
  { h: "SWW pomp",       w: 55,  f: "0",   val: function (d) { return d.i ? 1 : 0; } },                         // Q  i
  { h: "SWW-aanvoer (°C)",    w: 60, old: "Retour (°C)",  f: "0.0", val: k_("G") },                             // R  G aanvoer naar de SWW-boiler (v1.9)

  // ---- 5. Energie (P1 HomeWizard, gas, water) ----
  { h: "Vermogen (W)",       w: 70, f: "0",     val: k_("pb") },                                                // S  pb active_power_w (negatief = injectie)
  { h: "Kwartier (W)",       w: 65, f: "0",     val: k_("pk") },                                                // T  pk active_power_average_w (capaciteitstarief)
  { h: "Maandpiek (W)",      w: 70, f: "0",     val: k_("pl") },                                                // U  pl montly_power_peak_w
  { h: "Afname dag (kWh)",   w: 80, f: "0.000", val: k_("pf") },                                                // V  pf
  { h: "Afname nacht (kWh)", w: 80, f: "0.000", val: k_("pg") },                                                // W  pg
  { h: "Injectie dag (kWh)", w: 80, f: "0.000", val: k_("ph") },                                                // X  ph
  { h: "Injectie nacht (kWh)",w: 80, f: "0.000", val: k_("pi") },                                               // Y  pi
  { h: "Gas (m³)",           w: 75, f: "0.000", val: k_("ps") },                                                // Z  ps total_gas_m3
  { h: "Water (m³)",         w: 75, f: "0.000", val: k_("wb") },                                                // AA  wb meterstand
  { h: "Debiet (l/min)",     w: 65, f: "0.0",   val: k_("wc") },                                                // AB  wc

  // ---- 6. Verlichting en aanwezigheid ----
  { h: "Vermogen lampen (W)",   w: 70, f: "0",    val: k_("pw") },                                              // AC  pw (v1.8, Shelly's)
  { h: "Verbruik lampen (kWh)", w: 75, f: "0.00", val: k_("kwh") },                                             // AD  kwh (v1.8)
  { h: "Licht LDR",      w: 55,  val: function (d) { return d.l || 0; } },                                      // AE  l
  { h: "Nacht",          w: 45,  val: function (d) { return d.m || 0; } },                                      // AF  m
  { h: "MOV1",           w: 45,  val: function (d) { return d.t || 0; } },                                      // AG  t
  { h: "Bed",            w: 40,  val: function (d) { return d.n || 0; } },                                      // AH  n
  { h: "Pixel mode",     w: 70,  val: function (d) { return d.s || 0; } },                                      // AI  s
  { h: "Pixels aan",     w: 110, val: function (d) { return d.r || "P=00000000"; } },                           // AJ  r (tekst, bewaart nullen)
  { h: "R",              w: 35,  val: function (d) { return d.o || 0; } },                                      // AK  o
  { h: "G",              w: 35,  val: function (d) { return d.p || 0; } },                                      // AL  p
  { h: "B",              w: 35,  val: function (d) { return d.q || 0; } },                                      // AM  q

  // ---- 7. P1-details ----
  { h: "P1 status",          w: 55, f: "0",     val: k_("pa") },                                                // AN  pa 0 OK, 1 geen antwoord, 2 niet ingesteld, 3 ongeldige data
  { h: "Tarief",             w: 50, f: "0",     val: k_("pj") },                                                // AO  pj 1 = dag, 2 = nacht (België, te bevestigen)
  { h: "L1 (W)",             w: 55, f: "0",     val: k_("pc") },                                                // AP  pc
  { h: "L2 (W)",             w: 55, f: "0",     val: k_("pd") },                                                // AQ  pd (leeg bij 1 fase)
  { h: "L3 (W)",             w: 55, f: "0",     val: k_("pe") },                                                // AR  pe (leeg bij 1 fase)
  { h: "U L1 (V)",           w: 55, f: "0.0",   val: k_("pm") },                                                // AS  pm
  { h: "U L2 (V)",           w: 55, f: "0.0",   val: k_("pn") },                                                // AT  pn
  { h: "U L3 (V)",           w: 55, f: "0.0",   val: k_("po") },                                                // AU  po
  { h: "I L1 (A)",           w: 55, f: "0.00",  val: k_("pp") },                                                // AV  pp
  { h: "I L2 (A)",           w: 55, f: "0.00",  val: k_("pq") },                                                // AW  pq
  { h: "I L3 (A)",           w: 55, f: "0.00",  val: k_("pr") },                                                // AX  pr
  { h: "Stroomuitval",       w: 65, f: "0",     val: k_("pu") },                                                // AY  pu long_power_fail_count
  { h: "Gas tijd",           w: 125, val: function (d) { return gasTime_(d.pt); } },                            // AZ  pt gas_timestamp
  { h: "Water status",       w: 60, f: "0",     val: k_("wa") },                                                // BA  wa 0 OK, 1 geen antwoord, 2 niet ingesteld
  { h: "Dongle Wi-Fi (%)",   w: 65, f: "0",     val: k_("pv") },                                                // BB  pv

  // ---- 8. Diagnose ----
  { h: "Uptime (s)",     w: 60,  val: function (d) { return d.a || 0; } },                                      // BC  a
  { h: "Verwarming",     w: 70,  f: "0",   val: k_("J") },                                                      // BD  J verwarming aanwezig (0/1)
  { h: "SWW-boiler",     w: 70,  f: "0",   val: k_("K") },                                                      // BE  K SWW-boiler aanwezig (0/1)
  { h: "Vocht-bron",     w: 60,  f: "0",   val: k_("I") },                                                      // BF  I 0 = DHT22, 1 = SCD41, 2 = laatste geldige
  { h: "RSSI (dBm)",     w: 60,  val: function (d) { return d.u || 0; } },                                      // BG  u
  { h: "Heap vrij (KB)", w: 70,  val: function (d) { return d.v || 0; } },                                      // BH  v
  { h: "Heap blok (KB)", w: 70,  val: function (d) { return d.w || 0; } },                                      // BI  w
  { h: "Reset",          w: 80,  val: function (d) { return d.z || ""; } },                                     // BJ  z
  { h: "Boots",          w: 50,  val: k_("A") },                                                                // BK  A
  { h: "POST fouten",    w: 60,  val: k_("D") },                                                                // BL  D
  { h: "DHT reeks",      w: 55,  val: k_("B") },                                                                // BM  B
  { h: "DHT fouten",     w: 55,  val: k_("C") },                                                                // BN  C
];
const NUM_COLS = COLUMNS.length;  // 66 = A..BN

function getLogSheet_() {
  const ss = SpreadsheetApp.getActiveSpreadsheet();
  const named = ss.getSheetByName(SHEET_NAME);
  if (named) return named;
  const grids = ss.getSheets().filter(function (s) { return s.getType() === SpreadsheetApp.SheetType.GRID; });
  if (grids.length === 0) throw new Error("Geen rasterblad gevonden");
  return grids[0];
}
function colFormats_() {
  return COLUMNS.map(function (c) { return c.f || "General"; });
}

function doPost(e) {
  try {
    const data = JSON.parse(e.postData.contents);
    const sheet = getLogSheet_();
    const timestamp = Utilities.formatDate(new Date(), "Europe/Brussels", "yyyy-MM-dd HH:mm:ss");

    // Staat het blad nog in een oude kolomvolgorde, dan eerst herschikken (nooit gemengde rijen)
    try { if (needsReorder_(sheet)) herschikKolommen_(); } catch (err) { Logger.log("Herschikken fout: " + err); }

    const row = COLUMNS.map(function (c) { return c.val(data, timestamp); });
    sheet.appendRow(row);
    // Kop van een nieuwe kolom vanzelf invullen (rij 2), zonder het blad opnieuw op te bouwen
    try {
      if (sheet.getRange(2, 1).getValue() === COLUMNS[0].h) {
        for (let c = NUM_COLS; c >= 1 && !sheet.getRange(2, c).getValue(); c--) {   // v1.4a: alle ontbrekende koppen achteraan
          sheet.getRange(2, c).setValue(COLUMNS[c - 1].h).setFontSize(10).setFontColor("#ffffff").setBackground("#000000")
            .setHorizontalAlignment("center").setVerticalAlignment("middle").setWrap(true);
          sheet.setColumnWidth(c, COLUMNS[c - 1].w || 60);
        }
      }
    } catch (err) { Logger.log("Kop fout: " + err); }
    sheet.getRange(sheet.getLastRow(), 1, 1, NUM_COLS).setNumberFormats([colFormats_()]);

    // vorstalarm per mail; een fout hier mag het loggen nooit stoppen
    try { vorstAlarm_(data); } catch (err) { Logger.log("Alarm fout: " + err); }
    try { plxAlarm_(data); } catch (err) { Logger.log("Proliphix-alarm fout: " + err); }
    try { dhtAlarm_(data); } catch (err) { Logger.log("DHT-alarm fout: " + err); }

    // MAX_ROWS bewaking: verwijder oudste datarij als limiet overschreden
    if (sheet.getLastRow() - HEADER_ROWS > MAX_ROWS) {
      sheet.deleteRow(HEADER_ROWS + 1);
      Logger.log("MAX_ROWS (" + MAX_ROWS + ") bereikt — oudste rij verwijderd");
    }

    // Huisfilter: nieuw huis in de keuzelijst; actief filter ook over de nieuwe rij
    try {
      const lijstGewijzigd = addRoomToList_(sheet, data.room);
      const keuze = String(sheet.getRange(FILTER_CELL).getValue() || "ALL");
      if (keuze !== "ALL" || lijstGewijzigd) applyRoomFilter_(sheet, keuze);
    } catch (err) { Logger.log("Filter fout: " + err); }

    return ContentService
      .createTextOutput(JSON.stringify({
        status: "success", message: "Data gelogd", timestamp: timestamp,
        room: data.room || "?", uptime: data.a || 0
      }))
      .setMimeType(ContentService.MimeType.JSON);

  } catch (error) {
    Logger.log("doPost fout: " + error.toString());
    return ContentService
      .createTextOutput(JSON.stringify({ status: "error", message: error.toString() }))
      .setMimeType(ContentService.MimeType.JSON);
  }
}

// ============================================================
// HUISFILTER — keuzelijst in B1 (zelfde werking als de ROOM-Sheet)
// ============================================================

// Simple trigger: draait vanzelf als iemand de keuzelijst wijzigt.
function onEdit(e) {
  if (!e || !e.range) return;
  const sheet = e.range.getSheet();
  if (sheet.getName() !== SHEET_NAME) return;
  if (e.range.getA1Notation() !== FILTER_CELL) return;
  applyRoomFilter_(sheet, String(e.value || "ALL"));
}

// Filter op kolom Huis (B): één huis tonen, of alles (ALL). Verbergt alleen rijen, wist niets.
function applyRoomFilter_(sheet, keuze) {
  const bestaand = sheet.getFilter();
  if (bestaand) bestaand.remove();
  if (!keuze || keuze === "ALL") return;
  // v1.3b: filter vanaf rij 1, zodat de filterknopjes in de zwarte balk staan en niet in de koppen
  // (rij 2). Rij 2 valt dan binnen de gefilterde rijen: de formule laat de koprij altijd staan.
  // Geen komma's of puntkomma's in de formule (werkt in elke taalinstelling van de Sheet).
  const lastRow = Math.max(sheet.getLastRow(), HEADER_ROWS + 1);
  const range = sheet.getRange(1, 1, lastRow, NUM_COLS);
  const kol = columnLetter_(ROOM_COL);
  const kop = String(COLUMNS[ROOM_COL - 1].h).replace(/"/g, '""');
  const huis = String(keuze).replace(/"/g, '""');
  const formule = '=(($' + kol + '2="' + kop + '")+($' + kol + '2="' + huis + '"))>0';
  range.createFilter().setColumnFilterCriteria(ROOM_COL,
    SpreadsheetApp.newFilterCriteria().whenFormulaSatisfied(formule).build());
}

// Kolomnummer (1 = A) naar letter(s), bv. 2 -> "B", 63 -> "BK".
function columnLetter_(n) {
  let s = "";
  while (n > 0) { const m = (n - 1) % 26; s = String.fromCharCode(65 + m) + s; n = Math.floor((n - 1) / 26); }
  return s;
}

// Huis toevoegen aan de keuzelijst als het er nog niet in staat. true = lijst gewijzigd.
function addRoomToList_(sheet, room) {
  if (!room || room === "?") return false;
  room = String(room);
  const props = PropertiesService.getDocumentProperties();
  const rooms = JSON.parse(props.getProperty("rooms") || "[]");
  if (rooms.indexOf(room) !== -1) return false;
  rooms.push(room);
  rooms.sort();
  props.setProperty("rooms", JSON.stringify(rooms));
  setRoomDropdown_(sheet, rooms);
  return true;
}

function setRoomDropdown_(sheet, rooms) {
  const cell = sheet.getRange(FILTER_CELL);
  cell.setDataValidation(SpreadsheetApp.newDataValidation()
    .requireValueInList(["ALL"].concat(rooms), true).setAllowInvalid(false).build());
  if (!cell.getValue()) cell.setValue("ALL");
}

// Keuzelijst opbouwen uit alle room-namen in kolom B (menu: Huislijst herbouwen).
function huislijstHerbouwen() {
  const sheet = getLogSheet_();
  const n = sheet.getLastRow() - HEADER_ROWS;
  const rooms = [];
  if (n > 0) {
    sheet.getRange(HEADER_ROWS + 1, ROOM_COL, n, 1).getValues().forEach(function (r) {
      const v = String(r[0] || "");
      if (v && v !== "?" && rooms.indexOf(v) === -1) rooms.push(v);
    });
  }
  rooms.sort();
  PropertiesService.getDocumentProperties().setProperty("rooms", JSON.stringify(rooms));
  setRoomDropdown_(sheet, rooms);
  Logger.log("Keuzelijst: ALL, " + rooms.join(", "));
}

// ============================================================
// ALARM — vorstmail + "geen data"-melding
//  Alles PER HUIS (room-naam): eigen alarmtoestand, eigen "laatste POST".
//  1) vorstAlarm_(data) wordt bij elke POST aangeroepen vanuit doPost.
//     Zakt kamer/boiler/kelder onder zijn grens -> mail; hoogstens 1 per ALARM_PAUSE_H
//     uur per alarm; boven grens + ALARM_HYST -> herstelmail.
//     Boileralarm enkel als de SWW-boiler aanwezig is (K = 1 of ontbreekt).
//  2) uurlijkseControle() draait elk uur (tijd-trigger, gemaakt door Installeren) en meldt
//     als er NODATA_AFTER_H uur geen POST was; bij nieuwe data volgt een herstelmail.
// Lege of onbetrouwbare waarden (leeg of exact 0) geven géén alarm.
// De room-naam (Sjalay / Ysermonde) staat in het onderwerp van elke mail.
// ============================================================
const ALARM_MAIL     = 'filip.delannoy@gmail.com';
const ALARM_PAUSE_H  = 6;     // uren tussen twee mails voor hetzelfde alarm
const NODATA_AFTER_H = 3;     // uren zonder POST voordat "geen data" gemeld wordt
const ALARM_HYST     = 1.5;   // °C boven de alarmgrens voor de herstelmelding
const ALARM_TZ       = 'Europe/Brussels';

// key = sleutel in de JSON (d = kamer, k = boiler, E = kelder); needs = enkel als die functie-key niet 0 is
const ALARM_SENSORS = [
  { id: 'kamer',  key: 'd', label: 'Kamer',  limit: 3 },
  { id: 'boiler', key: 'k', label: 'Boiler', limit: 4, needs: 'K' },
  { id: 'kelder', key: 'E', label: 'Kelder', limit: 2 }
];

function alarmNum_(v) {
  if (v === null || v === undefined || v === '') return null;
  const n = Number(String(v).replace(',', '.'));
  return isFinite(n) ? n : null;
}
function alarmFmt_(v) { return v === null ? '—' : v.toFixed(1).replace('.', ',') + ' °C'; }
function alarmNow_() { return Utilities.formatDate(new Date(), ALARM_TZ, 'yyyy-MM-dd HH:mm'); }
function alarmSend_(subject, body) { MailApp.sendEmail(ALARM_MAIL, subject, body); }
function roomKey_(room) { return String(room || '?').replace(/[^A-Za-z0-9_-]/g, '_'); }
function alarmValuesText_(vals) {
  return ALARM_SENSORS.filter(function (s) { return vals[s.id] !== undefined; })
    .map(function (s) { return s.label + ': ' + alarmFmt_(vals[s.id]); }).join('\n');
}

// ---------- 1) controle bij elke POST ----------
function vorstAlarm_(data) {
  const lock = LockService.getScriptLock();
  if (!lock.tryLock(5000)) return;
  try {
    const props = PropertiesService.getScriptProperties();
    const now = Date.now();
    const house = String(data.room || '?');
    const rk = roomKey_(house) + '_';                         // prefix: elk huis eigen toestand
    props.setProperty(rk + 'lastPost', String(now));
    props.setProperty(rk + 'name', house);

    if (props.getProperty(rk + 'nodata_active') === '1') {
      props.deleteProperty(rk + 'nodata_active');
      props.deleteProperty(rk + 'nodata_last');
      alarmSend_('✅ ' + house + ' stuurt weer gegevens', 'De controller stuurt weer gegevens (' + alarmNow_() + ').');
    }

    const vals = {};
    ALARM_SENSORS.forEach(function (s) {
      if (s.needs && data[s.needs] === 0) return;           // functie niet aanwezig: geen alarm
      vals[s.id] = alarmNum_(data[s.key]);
    });

    ALARM_SENSORS.forEach(function (s) {
      if (!(s.id in vals)) return;
      const v = vals[s.id];
      if (v === null || v === 0) return;                      // geen betrouwbare waarde
      const active = props.getProperty(rk + 'al_' + s.id) === '1';
      const last = Number(props.getProperty(rk + 'last_' + s.id) || 0);
      if (v < s.limit) {
        if (!active || (now - last) >= ALARM_PAUSE_H * 3600 * 1000) {
          alarmSend_('⚠️ ' + house + ': ' + s.label + ' ' + alarmFmt_(v) + ' (grens ' + s.limit + ' °C)',
            s.label + ' is onder ' + s.limit + ' °C gezakt (vorstgevaar).\n\n' + alarmValuesText_(vals) +
            '\n\nTijdstip: ' + alarmNow_() + '\nVolgende mail voor dit alarm na ' + ALARM_PAUSE_H + ' uur.');
          props.setProperty(rk + 'al_' + s.id, '1');
          props.setProperty(rk + 'last_' + s.id, String(now));
        }
      } else if (active && v >= s.limit + ALARM_HYST) {
        alarmSend_('✅ ' + house + ': ' + s.label + ' weer ' + alarmFmt_(v),
          s.label + ' is weer boven ' + (s.limit + ALARM_HYST).toString().replace('.', ',') + ' °C.\n\n' +
          alarmValuesText_(vals) + '\n\nTijdstip: ' + alarmNow_());
        props.deleteProperty(rk + 'al_' + s.id);
        props.deleteProperty(rk + 'last_' + s.id);
      }
    });
  } finally {
    lock.releaseLock();
  }
}

// ---------- 1a) DHT22 uitgevallen (v1.10) ----------
// B = mislukte DHT22-lezingen op rij; de controller leest ±elke 5 s -> 180 = ±15 min.
const DHT_FAIL_ON = 180;
function dhtAlarm_(data) {
  const b = alarmNum_(data.B);
  if (b === null) return;
  const lock = LockService.getScriptLock();
  if (!lock.tryLock(5000)) return;
  try {
    const props = PropertiesService.getScriptProperties();
    const now = Date.now();
    const house = String(data.room || '?');
    const rk = roomKey_(house) + '_';
    const active = props.getProperty(rk + 'al_dht') === '1';
    const last = Number(props.getProperty(rk + 'last_dht') || 0);
    if (b >= DHT_FAIL_ON) {
      if (!active || (now - last) >= ALARM_PAUSE_H * 3600 * 1000) {
        alarmSend_('⚠️ ' + house + ': DHT22 uitgevallen',
          'De DHT22 (vocht en dauwpunt) geeft al ' + Math.round(b * 5 / 60) + ' minuten geen geldige meting (' + b + ' fouten op rij). ' +
          'De dauwpuntbeveiliging is gepauzeerd; de verwarming regelt verder op het gewone setpoint. ' +
          'Oplossing: de RJ45 aan de RoomSense uit- en insteken (spanning even weg), of de sensor vervangen.\n\nTijdstip: ' + alarmNow_() +
          '\nVolgende mail voor dit alarm na ' + ALARM_PAUSE_H + ' uur.');
        props.setProperty(rk + 'al_dht', '1');
        props.setProperty(rk + 'last_dht', String(now));
      }
    } else if (b === 0 && active) {
      alarmSend_('✅ ' + house + ': DHT22 meet weer', 'De DHT22 geeft weer geldige metingen.\n\nTijdstip: ' + alarmNow_());
      props.deleteProperty(rk + 'al_dht');
      props.deleteProperty(rk + 'last_dht');
    }
  } finally {
    lock.releaseLock();
  }
}

// ---------- 1b) Proliphix-thermostaat (enkel als de POST plx_al bevat) ----------
// plx_al bits (sketch v1.18f/v1.24): 1 geen antwoord > 10 min, 2 laag-temperatuuralarm, 4 Off, 32 hold (16 herstart: niet meer sinds v1.24).
const PLX_CLOCK_MAX_MIN = 10;   // klok meer dan zoveel minuten fout -> mail
const PLX_HOLD_DAYS     = 3;    // hold langer dan zoveel dagen -> herinnering (daarna elke 24 u)
const PLX_EVENTS = [
  { id: 'plx_nores', bit: 1,  repeatH: ALARM_PAUSE_H,
    on: 'Proliphix antwoordt niet', onTxt: 'De controller krijgt al meer dan 10 minuten geen antwoord van de Proliphix-thermostaat (netwerk, stroom of toestel?). De Proliphix regelt zelf verder als hij nog stroom heeft.',
    off: 'Proliphix antwoordt weer', offTxt: 'De Proliphix-thermostaat antwoordt weer.' },
  { id: 'plx_low',   bit: 2,  repeatH: ALARM_PAUSE_H,
    on: 'Proliphix: laag-temperatuuralarm', onTxt: 'De Proliphix meldt een laag-temperatuuralarm (onder zijn ingestelde grens): vorstgevaar.',
    off: 'Proliphix: laag-temperatuuralarm voorbij', offTxt: 'Het laag-temperatuuralarm van de Proliphix is voorbij.' },
  { id: 'plx_off',   bit: 4,  repeatH: ALARM_PAUSE_H,
    on: 'Proliphix staat op OFF', onTxt: 'De Proliphix staat op Off: er is GEEN vorstbeveiliging. Zet hem terug op Heat (webpagina van de Proliphix, Status & Control).',
    off: 'Proliphix staat weer op Heat', offTxt: 'De Proliphix staat niet meer op Off.' }
  // v1.10: geen mail meer bij een herstart (bit 16): de controller telt herstarts in NVS (/advanced)
];
function plxAlarm_(data) {
  if (data.plx_al === undefined || data.plx_al === null) return;
  const lock = LockService.getScriptLock();
  if (!lock.tryLock(5000)) return;
  try {
    const props = PropertiesService.getScriptProperties();
    const now = Date.now();
    const house = String(data.room || '?');
    const rk = roomKey_(house) + '_';
    const al = Number(data.plx_al) || 0;
    const info = '\n\nThermostaat: ' + (data.plx_t === null || data.plx_t === undefined ? '—' : alarmFmt_(Number(data.plx_t))) +
                 ', setpoint ' + (data.plx_sp === null || data.plx_sp === undefined ? '—' : alarmFmt_(Number(data.plx_sp))) +
                 ', status: ' + (data.plx_tx || '?') + '\nTijdstip: ' + alarmNow_();

    PLX_EVENTS.forEach(function (ev) {
      const isOn = (al & ev.bit) !== 0;
      const active = props.getProperty(rk + 'al_' + ev.id) === '1';
      const last = Number(props.getProperty(rk + 'last_' + ev.id) || 0);
      if (isOn) {
        if (!active || (ev.repeatH > 0 && (now - last) >= ev.repeatH * 3600 * 1000)) {
          alarmSend_('⚠️ ' + house + ': ' + ev.on, ev.onTxt + info);
          props.setProperty(rk + 'al_' + ev.id, '1');
          props.setProperty(rk + 'last_' + ev.id, String(now));
        }
      } else if (active) {
        if (ev.off) alarmSend_('✅ ' + house + ': ' + ev.off, ev.offTxt + info);
        props.deleteProperty(rk + 'al_' + ev.id);
        props.deleteProperty(rk + 'last_' + ev.id);
      }
    });

    // hold: herinnering na PLX_HOLD_DAYS dagen, daarna elke 24 u
    if (al & 32) {
      let since = Number(props.getProperty(rk + 'hold_since') || 0);
      if (!since) { since = now; props.setProperty(rk + 'hold_since', String(now)); }
      const last = Number(props.getProperty(rk + 'hold_last') || 0);
      if (now - since >= PLX_HOLD_DAYS * 86400 * 1000 && (now - last) >= 24 * 3600 * 1000) {
        const days = Math.floor((now - since) / 86400000);
        alarmSend_('🔔 ' + house + ': Proliphix staat al ' + days + ' dagen op hold',
          'De Proliphix staat al ' + days + ' dagen op hold (vast setpoint, schema uit). Vergeten "terug naar schema"? ' +
          'Dat kan op /advanced van de controller.' + info);
        props.setProperty(rk + 'hold_last', String(now));
      }
    } else if (props.getProperty(rk + 'hold_since')) {
      props.deleteProperty(rk + 'hold_since');
      props.deleteProperty(rk + 'hold_last');
    }

    // klok: plx_ck = lokale tijd van de Proliphix (s sinds 1970, als UTC gelezen) vs. Brusselse tijd nu
    if (data.plx_ck !== undefined && data.plx_ck !== null) {
      const loc = Utilities.formatDate(new Date(now), ALARM_TZ, "yyyy-MM-dd'T'HH:mm:ss");
      const p = loc.split(/[-T:]/).map(Number);
      const localSec = Date.UTC(p[0], p[1] - 1, p[2], p[3], p[4], p[5]) / 1000;
      const diffMin = Math.round((Number(data.plx_ck) - localSec) / 60);
      const active = props.getProperty(rk + 'al_plx_clock') === '1';
      const last = Number(props.getProperty(rk + 'last_plx_clock') || 0);
      if (Math.abs(diffMin) > PLX_CLOCK_MAX_MIN) {
        if (!active || (now - last) >= 24 * 3600 * 1000) {
          alarmSend_('⚠️ ' + house + ': klok Proliphix ' + Math.abs(diffMin) + ' min ' + (diffMin < 0 ? 'achter' : 'voor'),
            'De klok van de Proliphix loopt ' + Math.abs(diffMin) + ' minuten ' + (diffMin < 0 ? 'achter' : 'voor') +
            ', dus zijn schema schakelt op het verkeerde uur (zomer-/wintertijd?). Gelijkzetten: /advanced -> Proliphix-details -> Klok -> gelijkzetten.' + info);
          props.setProperty(rk + 'al_plx_clock', '1');
          props.setProperty(rk + 'last_plx_clock', String(now));
        }
      } else if (active && Math.abs(diffMin) <= PLX_CLOCK_MAX_MIN / 2) {
        alarmSend_('✅ ' + house + ': klok Proliphix weer juist', 'De klok van de Proliphix staat weer juist.' + info);
        props.deleteProperty(rk + 'al_plx_clock');
        props.deleteProperty(rk + 'last_plx_clock');
      }
    }
  } finally {
    lock.releaseLock();
  }
}

// ---------- 2) "geen data"-controle (tijd-trigger, elk uur), per huis ----------
function uurlijkseControle() {   // tijd-trigger (elk uur), gemaakt door Installeren
  const lock = LockService.getScriptLock();
  if (!lock.tryLock(5000)) return;
  try {
    const props = PropertiesService.getScriptProperties();
    const all = props.getProperties();
    const now = Date.now();
    Object.keys(all).forEach(function (key) {
      if (!/_lastPost$/.test(key)) return;
      const rk = key.slice(0, -'lastPost'.length);           // bv. "Sjalay_"
      const house = all[rk + 'name'] || rk.slice(0, -1);
      const lastPost = Number(all[key] || 0);
      if (!lastPost) return;
      const hours = (now - lastPost) / 3600000;
      if (hours < NODATA_AFTER_H) return;
      const active = all[rk + 'nodata_active'] === '1';
      const last = Number(all[rk + 'nodata_last'] || 0);
      if (!active || (now - last) >= ALARM_PAUSE_H * 3600 * 1000) {
        const since = Utilities.formatDate(new Date(lastPost), ALARM_TZ, 'yyyy-MM-dd HH:mm');
        alarmSend_('⚠️ ' + house + ' stuurt geen gegevens meer',
          'Laatste gegevens ontvangen: ' + since + ' (' + Math.floor(hours) + ' uur geleden).\n' +
          'Mogelijke oorzaken: stroom, Wi-Fi/internet, een vastgelopen controller.\n\nTijdstip: ' + alarmNow_());
        props.setProperty(rk + 'nodata_active', '1');
        props.setProperty(rk + 'nodata_last', String(now));
      }
    });
  } finally {
    lock.releaseLock();
  }
}

// ============================================================
// KOLOMMEN HERSCHIKKEN — verplaatst de bestaande kolommen naar de volgorde van COLUMNS
// (gegevens blijven bewaard) en zet koppen, breedtes en notaties. Doet niets als alles al klopt.
// Aangeroepen door Installeren en vanzelf door doPost als het nodig is.
// ============================================================
function needsReorder_(sheet) {
  if (sheet.getLastRow() < 2 || sheet.getRange(2, 1).getValue() !== COLUMNS[0].h) return false;   // geen koprij
  const kop = sheet.getRange(2, 1, 1, Math.min(sheet.getLastColumn(), NUM_COLS)).getValues()[0];
  for (let i = 0; i < NUM_COLS; i++) if (String(kop[i] || "") !== COLUMNS[i].h) return true;
  return false;
}
function herschikKolommen_() {
  const lock = LockService.getScriptLock();
  if (!lock.tryLock(30000)) throw new Error("Blad bezet, probeer opnieuw");
  try {
    const sheet = getLogSheet_();
    if (!needsReorder_(sheet)) { Logger.log("Kolommen staan al in de juiste volgorde."); return; }
    const filter = sheet.getFilter();
    if (filter) filter.remove();
    if (sheet.getMaxColumns() < NUM_COLS) sheet.insertColumnsAfter(sheet.getMaxColumns(), NUM_COLS - sheet.getMaxColumns());
    const lastCol = Math.max(sheet.getLastColumn(), NUM_COLS);
    let kop = sheet.getRange(2, 1, 1, lastCol).getValues()[0].map(function (v) { return String(v || ""); });
    const ontbreekt = [], omgerekend = [];
    for (let i = 0; i < NUM_COLS; i++) {
      const c = COLUMNS[i];
      let pos = kop.indexOf(c.h);
      let viaOud = false;
      if (pos < 0 && c.old) { pos = kop.indexOf(c.old); viaOud = pos >= 0; }
      if (pos < 0) {                                           // kolom bestaat nog niet: lege kolom invoegen op zijn plaats
        ontbreekt.push(c.h);
        sheet.insertColumnBefore(i + 1);
        kop.splice(i, 0, c.h);
        continue;
      }
      if (pos !== i) {
        sheet.moveColumns(sheet.getRange(1, pos + 1, sheet.getMaxRows(), 1), i + 1);
        const v = kop.splice(pos, 1)[0];
        kop.splice(i, 0, v);
      }
      // v1.7: andere eenheid (bv. minuten -> uren): bestaande waarden omrekenen, één keer (kop krijgt hierna de nieuwe naam)
      const nData = sheet.getLastRow() - HEADER_ROWS;
      if (viaOud && c.conv && nData > 0) {
        const r = sheet.getRange(HEADER_ROWS + 1, i + 1, nData, 1);
        r.setValues(r.getValues().map(function (row) { return [c.conv(row[0])]; }));
        omgerekend.push(c.h);
      }
    }
    // koppen (nieuwe namen), breedtes en notaties
    const koprij = sheet.getRange(2, 1, 1, NUM_COLS);
    koprij.setValues([COLUMNS.map(function (c) { return c.h; })]);
    koprij.setFontSize(10).setFontColor("#ffffff").setBackground("#000000")
          .setHorizontalAlignment("center").setVerticalAlignment("middle").setWrap(true);
    COLUMNS.forEach(function (c, i) { sheet.setColumnWidth(i + 1, c.w || 60); });
    const lastRow = Math.max(sheet.getLastRow(), HEADER_ROWS + 1);
    COLUMNS.forEach(function (c, i) {
      if (c.f) sheet.getRange(HEADER_ROWS + 1, i + 1, lastRow - HEADER_ROWS, 1).setNumberFormat(c.f);
    });
    const keuze = rij1Herstellen_(sheet);
    applyRoomFilter_(sheet, keuze);
    Logger.log("Kolommen herschikt (" + NUM_COLS + " kolommen)." +
      (ontbreekt.length ? " Niet gevonden (lege kolom ingevoegd): " + ontbreekt.join(", ") : "") +
      (omgerekend.length ? " Omgerekend: " + omgerekend.join(", ") + "." : ""));
  } finally {
    lock.releaseLock();
  }
}

// v1.9: rij 1 opnieuw opbouwen na het verschuiven van kolommen (de cellen van rij 1 schuiven mee met hun kolom).
// A1 "Huisfilter →", keuzelijst in FILTER_CELL (huidige keuze blijft), titel in D1. Geeft de keuze terug.
function rij1Herstellen_(sheet) {
  const cel = sheet.getRange(FILTER_CELL);
  let keuze = String(cel.getValue() || "ALL");
  const rooms = JSON.parse(PropertiesService.getDocumentProperties().getProperty("rooms") || "[]");
  if (keuze !== "ALL" && rooms.indexOf(keuze) === -1) keuze = "ALL";
  const rij = sheet.getRange(1, 2, 1, sheet.getMaxColumns() - 1);
  rij.clearContent().clearDataValidations()
     .setBackground("#222222").setFontColor("#cccccc").setFontSize(9).setFontWeight("normal")
     .setFontStyle("normal").setHorizontalAlignment("left").setVerticalAlignment("middle");
  sheet.getRange("A1").setValue("Huisfilter →").setHorizontalAlignment("right").setFontStyle("italic");
  cel.setBackground("#ffffff").setFontColor("#000000").setFontSize(10).setFontWeight("bold").setHorizontalAlignment("center");
  setRoomDropdown_(sheet, rooms);
  cel.setValue(keuze);
  sheet.getRange("D1").setValue(TITLE + "  |  " + SpreadsheetApp.getActiveSpreadsheet().getUrl())
       .setFontStyle("italic").setHorizontalAlignment("left");
  return keuze;
}

// Lege Sheet: rij 1 (huisfilter + titel) en rij 2 (koppen) aanmaken.
function koppenZetten_() {
  const sheet = getLogSheet_();
  const ss    = SpreadsheetApp.getActiveSpreadsheet();
  if (sheet.getFilter()) sheet.getFilter().remove();

  // Oude koprijen weg: rij 2 = kolomtitels; rij 1 = titel (oud: in A1, nieuw: in D1)
  if (sheet.getLastRow() >= 2 && sheet.getRange(2, 1).getValue() === "Tijdstempel") {
    sheet.deleteRow(2);
  }
  if (sheet.getLastRow() >= 1) {
    const a1 = String(sheet.getRange(1, 1).getValue() || "");
    const d1 = String(sheet.getRange(1, 4).getValue() || "");
    if (a1.indexOf("CONTROLLER DATA LOGGER") >= 0 || d1.indexOf("CONTROLLER DATA LOGGER") >= 0) sheet.deleteRow(1);
  }
  if (sheet.getMaxColumns() < NUM_COLS) sheet.insertColumnsAfter(sheet.getMaxColumns(), NUM_COLS - sheet.getMaxColumns());

  // Rij 1: A1 "Huisfilter →", B1 keuzelijst, D1 titel + URL
  sheet.insertRowBefore(1);
  sheet.getRange(1, 1, 1, sheet.getMaxColumns())
       .setBackground("#222222").setFontColor("#cccccc").setFontSize(9).setVerticalAlignment("middle");
  sheet.getRange("A1").setValue("Huisfilter →").setHorizontalAlignment("right").setFontStyle("italic");
  sheet.getRange(FILTER_CELL).setBackground("#ffffff").setFontColor("#000000").setFontSize(10)
       .setFontWeight("bold").setHorizontalAlignment("center");
  sheet.getRange("D1").setValue(TITLE + "  |  " + ss.getUrl()).setFontStyle("italic").setHorizontalAlignment("left");
  sheet.setRowHeight(1, 24);

  // Rij 2: kolomtitels
  const headers = COLUMNS.map(function (c) { return c.h; });
  sheet.insertRowBefore(2);
  const headerRange = sheet.getRange(2, 1, 1, NUM_COLS);
  headerRange.setValues([headers]);
  headerRange.setFontSize(10).setFontWeight("normal").setFontStyle("normal")
             .setFontColor("#ffffff").setBackground("#000000")
             .setHorizontalAlignment("center").setVerticalAlignment("middle").setWrap(true);
  sheet.setRowHeight(2, 40);

  COLUMNS.forEach(function (c, i) { sheet.setColumnWidth(i + 1, c.w || 60); });

  // Getalnotatie voor alle bestaande datarijen
  const lastRow = Math.max(sheet.getLastRow(), 3);
  COLUMNS.forEach(function (c, i) {
    if (c.f) sheet.getRange(3, i + 1, lastRow - 2, 1).setNumberFormat(c.f);
  });

  sheet.setFrozenRows(2);
  sheet.setFrozenColumns(1);
  huislijstHerbouwen();                      // keuzelijst uit de bestaande data
  sheet.getRange(FILTER_CELL).setValue("ALL");
  Logger.log("Headers aangemaakt: " + NUM_COLS + " kolommen (A t/m " + columnLetter_(NUM_COLS) + "). MAX_ROWS = " + MAX_ROWS);
}

// ============================================================
// MENU "Vakantiehuizen" en de 4 functies die je zelf uitvoert
// ============================================================
function onOpen() {
  SpreadsheetApp.getUi().createMenu("Vakantiehuizen")
    .addItem("Installeren / herstellen", "installeren")
    .addItem("Testmails sturen", "testmailsSturen")
    .addItem("Alarmen wissen", "alarmenWissen")
    .addItem("Huislijst herbouwen", "huislijstHerbouwen")
    .addToUi();
}
function melding_(tekst) {
  Logger.log(tekst);
  try { SpreadsheetApp.getActiveSpreadsheet().toast(tekst, "Vakantiehuizen", 8); } catch (e) {}
}

// Installeren / herstellen: koppen (of kolommen herschikken), uurlijkse controle, huislijst.
// Veilig om opnieuw uit te voeren. De eerste keer vraagt Google toestemming (Sheet, mail, triggers).
function installeren() {
  const sheet = getLogSheet_();
  if (sheet.getLastRow() < 2 || sheet.getRange(2, 1).getValue() !== COLUMNS[0].h) koppenZetten_();
  else herschikKolommen_();
  ScriptApp.getProjectTriggers().forEach(function (t) {
    const f = t.getHandlerFunction();
    if (f === "uurlijkseControle" || f === "sjalayNoDataCheck") ScriptApp.deleteTrigger(t);   // ook de oude naam (≤ v1.5)
  });
  ScriptApp.newTrigger("uurlijkseControle").timeBased().everyHours(1).create();
  huislijstHerbouwen();
  melding_("Installeren klaar: " + NUM_COLS + " kolommen, uurlijkse controle aan. Mails gaan naar " + ALARM_MAIL + ".");
}

// Testmails sturen: 1 proefmail + 1 vorstalarm + 1 Proliphix-alarm voor huis "TEST"; ruimt daarna op.
function testmailsSturen() {
  alarmSend_("Vakantiehuizen: proefmail", "Proefmail van het alarmscript (" + alarmNow_() + ").\n\n" +
    "Vorstgrenzen: kamer " + ALARM_SENSORS[0].limit + " °C, boiler " + ALARM_SENSORS[1].limit + " °C, kelder " +
    ALARM_SENSORS[2].limit + " °C. Proliphix: klok > " + PLX_CLOCK_MAX_MIN + " min fout, hold > " + PLX_HOLD_DAYS + " dagen.");
  vorstAlarm_({ room: "TEST", d: 2.5 });
  plxAlarm_({ room: "TEST", plx_t: 2.5, plx_sp: 5.0, plx_tx: "staat UIT (Off)", plx_al: 4 });
  const props = PropertiesService.getScriptProperties();
  Object.keys(props.getProperties()).forEach(function (k) { if (k.indexOf("TEST_") === 0) props.deleteProperty(k); });
  melding_("3 testmails verstuurd naar " + ALARM_MAIL + " (proef, vorst, Proliphix). Testtoestand gewist.");
}

// Alarmen wissen: alle alarmtoestand op nul (na een storing of tests). Een huis dat niet meer
// post, wordt daarna ook niet meer opgevolgd voor "geen data" (tot het weer iets stuurt).
function alarmenWissen() {
  PropertiesService.getScriptProperties().deleteAllProperties();
  melding_("Alle alarmtoestand gewist.");
}
