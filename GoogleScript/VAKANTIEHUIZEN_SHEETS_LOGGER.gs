// ============================================================
// VAKANTIEHUIZEN (SJALAY / YSERMONDE) CONTROLLER DATA LOGGER - Google Apps Script v1.5
// Ontvangt JSON-push van de vakantiehuis-controllers (ESP32-C6, één sketch voor
// Sjalay en Ysermonde) en logt naar ÉÉN Google Sheet, tabblad "Data", voor alle huizen
// (zelfde URL in /settings van elk huis). Huisfilter: keuzelijst in C1 (ALL of één huis),
// zoals in de ROOM-Sheet (ROOM-script v1.6).
//
// v1.0 (1okt26): eerste versie voor Sjalay, 26 kolommen (A..Z).
// v1.1 (25okt26): 34 kolommen (A..AH). Nieuw: AA Reset-reden, AB Boots, AC DHT-reeks,
//                 AD DHT-fouten, AE POST-fouten, AF Kelder, AG Ketelpomp, AH Retour.
//                 JSON null -> lege cel. Kolom E = EFFECTIEF setpoint (veld y).
// v1.2 (2nov26): Vorstalarm per mail + "geen data"-melding; logt naar tabblad "Data".
// v1.3 (24nov26): VOLLEDIG SCHEMA (bedoeld als eindschema, ook voor latere sketchversies):
//                 63 kolommen (A..BK), NIEUWE VOLGORDE per soort data (zoals de ROOM-Sheet):
//                 1 identiteit (A-C) · 2 verwarming en binnenklimaat (D-M, incl. CO2 en vocht-bron)
//                 · 3 andere temperaturen (N-P) · 4 SWW (Q-T) · 5 elektriciteit en gas, HomeWizard
//                 P1 (U-AP) · 6 water (AQ-AS) · 7 licht, pixels, beweging (AT-BB) · 8 controller en
//                 diagnose (BC-BK). Nieuwe keys: H CO2, I vocht-bron, J/K functies, pa..pv P1, wa..wc water.
//                 v1.3a (25nov26): archiveerEnNieuweKoppen() hief het vastzetten van rij 1-2 niet op
//                 -> "niet mogelijk alle niet-vastgezette rijen te verwijderen". Opgelost; een tweede
//                 poging maakt geen tweede (leeg) archief.
//                 v1.3b (27nov26): de filter begint op rij 1 (zwarte balk) i.p.v. rij 2, zodat de
//                 filterknopjes niet meer in de kolomkoppen staan (die wrapten en werden onleesbaar).
//                 Criterium = formule "koprij OF gekozen huis", zodat rij 2 altijd zichtbaar blijft.
//                 Overstap: archiveerEnNieuweKoppen() eenmalig (oude rijen naar tabblad "Archief v1.2",
//                 "Data" leeg met de nieuwe koppen). Grafieken op andere tabbladen opnieuw instellen.
// v1.4 (29nov26): Proliphix-thermostaat (Ysermonde, sketch v1.18f):
//                 - kolom 64 (BL) "Branduren (min)" = key plx_bu (teller van de Proliphix). De kop
//                   wordt bij de eerste POST vanzelf geschreven (geen archief/nieuwe koppen nodig).
//                 - waarschuwingsmails per huis (plxAlarmCheck), elk met herstelmelding:
//                   geen antwoord > 1 u, laag-temperatuuralarm, Proliphix op Off, herstart
//                   (stroomonderbreking?), klok meer dan PLX_CLOCK_MAX_MIN fout (plx_ck vs. Brusselse
//                   tijd), hold langer dan PLX_HOLD_DAYS dagen (herinnering elke dag).
//                 Na het plakken: Implementeren -> Implementaties beheren -> potlood -> Versie: Nieuwe
//                 versie -> Implementeren (zelfde URL). Test: testPlxAlarm() (huis "TEST").
// v1.4a (3dec26): kolom 65 (BM) "DS kamer (°C)" = key dsk: de eigen DS-kamersensor als Temp1 de
//                 Proliphix is (Ysermonde, sketch v1.18g). Sjalay stuurt dsk niet -> lege cel.
//                 Koppen van nieuwe kolommen worden bij de eerste POST vanzelf ingevuld.
// v1.5 (3dec26): NIEUWE KOLOMVOLGORDE per soort (zelfde volgorde als /json vanaf sketch v1.18h):
//                 A-C identiteit · D-J temperaturen · K-O vocht en lucht · P-S verwarming · T-V SWW
//                 · W-Y licht en beweging · Z-AE verlichting · AF-AX elektriciteit · AY-BC gas en water
//                 · BD-BM diagnose. Nieuwe namen: Temp1 -> "Kamer (°C)", Temp2 -> "DHT22 (°C)", Kamer -> "Huis".
//                 herschikKolommen() VERPLAATST de bestaande kolommen (oude rijen blijven bewaard, geen
//                 archief). doPost doet dat ook vanzelf bij de eerste POST als het nog niet gebeurd is,
//                 zodat er nooit rijen in de verkeerde volgorde bijkomen.
//                 Ontbrekende keys (oudere sketch, functie niet aanwezig) -> lege cel.
//                 Kolommen worden uit één tabel (COLUMNS) opgebouwd: kop, key, notatie, breedte.
//                 Eén Sheet voor alle huizen: keuzelijst in C1 (ALL + elke room-naam die ooit
//                 postte) zet een filter op kolom C (verbergt enkel rijen, wist niets); titel
//                 staat nu in D1. Grafieken op andere tabbladen tonen dan enkel het gekozen huis
//                 (zolang "verborgen gegevens tonen" in de grafiek uit staat).
//                 Alarm PER HUIS: eigen alarmtoestand en "geen data"-controle per room-naam,
//                 room-naam in het onderwerp; boileralarm enkel als SWW aanwezig is (K ≠ 0).
//                 Na het bijwerken: archiveerEnNieuweKoppen() eenmalig (zie hierboven).
//
// ⚠️  DEPLOYMENT INSTRUCTIE (BELANGRIJK):
//   Gebruik bij elke update: "Implementeren" → "Implementaties beheren"
//   → potlood-icoon (Bewerken) → Versie: "Nieuwe versie" → Implementeren
//   De URL blijft dan DEZELFDE → Settings op de controller hoeft niet aangepast te worden!
//   "Nieuwe implementatie" geeft ALTIJD een nieuwe URL → logging stopt
//   tot je de nieuwe URL ook in Settings invult.
// ============================================================

// ============================================================
// ⚙️  CONFIGURATIE — pas hier aan zonder de rest aan te raken
// ============================================================
const MAX_ROWS    = 50000;  // Maximum aantal datarijen (excl. headers), ALLE huizen samen; oudste rij verdwijnt
                            // (2 huizen om de 5 min ≈ 87 dagen per huis)
const HEADER_ROWS = 2;      // Rij 1 = keuzelijst (C1) + titel (D1), Rij 2 = kolomtitels
const SHEET_NAME  = "Data"; // naam van het tabblad met de logrijen
const FILTER_CELL = "C1";   // keuzelijst huisfilter (boven de kolom "Huis")
const ROOM_COL    = 3;      // kolom C = Kamer (room-naam van de controller)
const TITLE       = "VAKANTIEHUIZEN CONTROLLER DATA LOGGER v1.5";
// ============================================================

// null/undefined (ongeldige of ontbrekende meting) -> lege cel; anders de waarde (0 blijft 0)
function blank(v) {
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
// ⚠️ Volgorde = kolomvolgorde. Nooit een kolom tussenvoegen of verwijderen:
//    nieuwe kolommen enkel ACHTERAAN (anders verschuift de bestaande data).
// ------------------------------------------------------------
function k_(key) { return function (d) { return blank(d[key]); }; }

const COLUMNS = [
  // v1.5: "old" = kop vóór v1.5 (voor herschikKolommen), enkel waar de naam veranderde.
  // ---- 1. Identiteit ----
  { h: "Tijdstempel",    w: 130, f: "yyyy-mm-dd hh:mm:ss", val: function (d, ts) { return ts; } },       // A
  { h: "Uptime (s)",     w: 60,  val: function (d) { return d.a || 0; } },                                // B  a
  { h: "Huis",           w: 80,  old: "Kamer", val: function (d) { return d.room || "?"; } },             // C  room (huisfilter in C1)

  // ---- 2. Temperaturen ----
  { h: "Kamer (°C)",     w: 60,  f: "0.0", old: "Temp1 (°C)", val: k_("d") },                              // D  d kamer, regeling (DS of Proliphix)
  { h: "DS kamer (°C)",  w: 60,  f: "0.0", val: k_("dsk") },                                              // E  dsk enkel met Proliphix
  { h: "DHT22 (°C)",     w: 60,  f: "0.0", old: "Temp2 (°C)", val: k_("e") },                              // F  e DHT22 rauw
  { h: "Kelder (°C)",    w: 60,  f: "0.0", val: k_("E") },                                                // G  E
  { h: "Boiler (°C)",    w: 60,  f: "0.0", val: k_("k") },                                                // H  k
  { h: "Ketelpomp (°C)", w: 65,  f: "0.0", val: k_("F") },                                                // I  F
  { h: "Retour (°C)",    w: 60,  f: "0.0", val: k_("G") },                                                // J  G

  // ---- 3. Vocht en lucht ----
  { h: "Vocht (%)",      w: 50,  f: "0.0", val: k_("f") },                                                // K  f
  { h: "Dauwpt (°C)",    w: 60,  f: "0.0", val: k_("g") },                                                // L  g
  { h: "Dew Alert",      w: 55,  val: function (d) { return d.h || 0; } },                                // M  h
  { h: "Vocht-bron",     w: 60,  f: "0",   val: k_("I") },                                                // N  I 0 = DHT22, 1 = SCD41, 2 = laatste geldige
  { h: "CO2 (ppm)",      w: 60,  f: "0",   val: k_("H") },                                                // O  H SCD41

  // ---- 4. Verwarming ----
  { h: "Verwarming",     w: 70,  f: "0",   val: k_("J") },                                                // P  J verwarming aanwezig (0/1)
  { h: "HEAT",           w: 45,  val: function (d) { return d.b || 0; } },                                // Q  b ketelvraag
  { h: "Set (°C)",       w: 55,  f: "0.0", val: function (d) { return d.y != null ? d.y : (d.c || 0); } },// R  y effectief setpoint
  { h: "Branduren (min)", w: 70, val: k_("plx_bu") },                                                     // S  plx_bu (Proliphix)

  // ---- 5. Sanitair warm water ----
  { h: "SWW-boiler",     w: 70,  f: "0",   val: k_("K") },                                                // T  K SWW-boiler aanwezig (0/1)
  { h: "SWW pomp",       w: 55,  f: "0",   val: function (d) { return d.i ? 1 : 0; } },                  // U  i
  { h: "SWW Set (°C)",   w: 65,  val: function (d) { return d.j || 0; } },                                // V  j

  // ---- 6. Licht en beweging ----
  { h: "Licht LDR",      w: 55,  val: function (d) { return d.l || 0; } },                                // W  l
  { h: "Nacht",          w: 45,  val: function (d) { return d.m || 0; } },                                // X  m
  { h: "MOV1",           w: 45,  val: function (d) { return d.t || 0; } },                                // Y  t

  // ---- 7. Verlichting ----
  { h: "Bed",            w: 40,  val: function (d) { return d.n || 0; } },                                // Z  n
  { h: "R",              w: 35,  val: function (d) { return d.o || 0; } },                                // AA o
  { h: "G",              w: 35,  val: function (d) { return d.p || 0; } },                                // AB p
  { h: "B",              w: 35,  val: function (d) { return d.q || 0; } },                                // AC q
  { h: "Pixels aan",     w: 110, val: function (d) { return d.r || "P=00000000"; } },                     // AD r (tekst, bewaart nullen)
  { h: "Pixel mode",     w: 70,  val: function (d) { return d.s || 0; } },                                // AE s

  // ---- 8. Elektriciteit (HomeWizard P1-meter) ----
  { h: "P1 status",          w: 55, f: "0",     val: k_("pa") }, // AF pa 0 OK, 1 geen antwoord, 2 niet ingesteld, 3 ongeldige data
  { h: "Vermogen (W)",       w: 70, f: "0",     val: k_("pb") }, // AG pb active_power_w (negatief = injectie)
  { h: "L1 (W)",             w: 55, f: "0",     val: k_("pc") }, // AH pc
  { h: "L2 (W)",             w: 55, f: "0",     val: k_("pd") }, // AI pd (leeg bij 1 fase)
  { h: "L3 (W)",             w: 55, f: "0",     val: k_("pe") }, // AJ pe (leeg bij 1 fase)
  { h: "Kwartier (W)",       w: 65, f: "0",     val: k_("pk") }, // AK pk active_power_average_w (capaciteitstarief)
  { h: "Maandpiek (W)",      w: 70, f: "0",     val: k_("pl") }, // AL pl montly_power_peak_w
  { h: "Tarief",             w: 50, f: "0",     val: k_("pj") }, // AM pj 1 = dag, 2 = nacht (België, te bevestigen)
  { h: "Afname dag (kWh)",   w: 80, f: "0.000", val: k_("pf") }, // AN pf
  { h: "Afname nacht (kWh)", w: 80, f: "0.000", val: k_("pg") }, // AO pg
  { h: "Injectie dag (kWh)", w: 80, f: "0.000", val: k_("ph") }, // AP ph
  { h: "Injectie nacht (kWh)",w: 80, f: "0.000", val: k_("pi") }, // AQ pi
  { h: "U L1 (V)",           w: 55, f: "0.0",   val: k_("pm") }, // AR pm
  { h: "U L2 (V)",           w: 55, f: "0.0",   val: k_("pn") }, // AS pn
  { h: "U L3 (V)",           w: 55, f: "0.0",   val: k_("po") }, // AT po
  { h: "I L1 (A)",           w: 55, f: "0.00",  val: k_("pp") }, // AU pp
  { h: "I L2 (A)",           w: 55, f: "0.00",  val: k_("pq") }, // AV pq
  { h: "I L3 (A)",           w: 55, f: "0.00",  val: k_("pr") }, // AW pr
  { h: "Stroomuitval",       w: 65, f: "0",     val: k_("pu") }, // AX pu long_power_fail_count

  // ---- 9. Gas en water ----
  { h: "Gas (m³)",           w: 75, f: "0.000", val: k_("ps") }, // AY ps total_gas_m3
  { h: "Gas tijd",           w: 125, val: function (d) { return gasTime_(d.pt); } }, // AZ pt gas_timestamp
  { h: "Water status",       w: 60, f: "0",     val: k_("wa") }, // BA wa 0 OK, 1 geen antwoord, 2 niet ingesteld
  { h: "Water (m³)",         w: 75, f: "0.000", val: k_("wb") }, // BB wb meterstand
  { h: "Debiet (l/min)",     w: 65, f: "0.0",   val: k_("wc") }, // BC wc

  // ---- 10. Controller en diagnose ----
  { h: "Dongle Wi-Fi (%)",   w: 65, f: "0",     val: k_("pv") }, // BD pv
  { h: "RSSI (dBm)",     w: 60,  val: function (d) { return d.u || 0; } },                                // BE u
  { h: "Heap vrij (KB)", w: 70,  val: function (d) { return d.v || 0; } },                                // BF v
  { h: "Heap blok (KB)", w: 70,  val: function (d) { return d.w || 0; } },                                // BG w
  { h: "Reset",          w: 80,  val: function (d) { return d.z || ""; } },                               // BH z
  { h: "Boots",          w: 50,  val: k_("A") },                                                          // BI A
  { h: "POST fouten",    w: 60,  val: k_("D") },                                                          // BJ D
  { h: "DS count",       w: 55,  val: function (d) { return d.x || 0; } },                                // BK x
  { h: "DHT reeks",      w: 55,  val: k_("B") },                                                          // BL B
  { h: "DHT fouten",     w: 55,  val: k_("C") },                                                          // BM C
];
const NUM_COLS = COLUMNS.length;  // 65 = A..BM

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

    // v1.5: staat het blad nog in de oude kolomvolgorde, dan eerst herschikken (nooit gemengde rijen)
    try { if (needsReorder_(sheet)) herschikKolommen(); } catch (err) { Logger.log("Herschikken fout: " + err); }

    const row = COLUMNS.map(function (c) { return c.val(data, timestamp); });
    sheet.appendRow(row);
    // v1.4: kop van een nieuwe kolom vanzelf invullen (rij 2), zonder het blad opnieuw op te bouwen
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
    try { sjalayAlarmCheck(data); } catch (err) { Logger.log("Alarm fout: " + err); }
    try { plxAlarmCheck(data); } catch (err) { Logger.log("Proliphix-alarm fout: " + err); }   // v1.4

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
// HUISFILTER — keuzelijst in C1 (zelfde werking als de ROOM-Sheet)
// ============================================================

// Simple trigger: draait vanzelf als iemand de keuzelijst wijzigt.
function onEdit(e) {
  if (!e || !e.range) return;
  const sheet = e.range.getSheet();
  if (sheet.getName() !== SHEET_NAME) return;
  if (e.range.getA1Notation() !== FILTER_CELL) return;
  applyRoomFilter_(sheet, String(e.value || "ALL"));
}

// Filter op kolom C: één huis tonen, of alles (ALL). Verbergt alleen rijen, wist niets.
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

// Kolomnummer (1 = A) naar letter(s), bv. 3 -> "C", 63 -> "BK".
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

// Eenmalig handig na de overstap: keuzelijst opbouwen uit alle room-namen in kolom C.
function rebuildRoomList() {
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
//  v1.3: alles PER HUIS (room-naam): eigen alarmtoestand, eigen "laatste POST".
//  1) sjalayAlarmCheck(data) wordt bij elke POST aangeroepen vanuit doPost.
//     Zakt kamer/boiler/kelder onder zijn grens -> mail; hoogstens 1 per ALARM_PAUSE_H
//     uur per alarm; boven grens + ALARM_HYST -> herstelmail.
//     v1.3: boileralarm enkel als de SWW-boiler aanwezig is (K = 1 of ontbreekt).
//  2) sjalayNoDataCheck() draait elk uur (tijd-trigger, installTrigger()) en meldt
//     als er NODATA_AFTER_H uur geen POST was; bij nieuwe data volgt een herstelmail.
// Lege of onbetrouwbare waarden (leeg of exact 0) geven géén alarm.
// v1.3: de room-naam (Sjalay / Ysermonde) staat in het onderwerp van elke mail.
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
function sjalayAlarmCheck(data) {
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

// ---------- 1b) v1.4: Proliphix-thermostaat (enkel als de POST plx_al bevat) ----------
// plx_al bits (sketch v1.18f): 1 geen antwoord > 1 u, 2 laag-temperatuuralarm, 4 Off, 16 herstart < 1 u, 32 hold.
const PLX_CLOCK_MAX_MIN = 10;   // klok meer dan zoveel minuten fout -> mail
const PLX_HOLD_DAYS     = 3;    // hold langer dan zoveel dagen -> herinnering (daarna elke 24 u)
const PLX_EVENTS = [
  { id: 'plx_nores', bit: 1,  repeatH: ALARM_PAUSE_H,
    on: 'Proliphix antwoordt niet', onTxt: 'De controller krijgt al meer dan een uur geen antwoord van de Proliphix-thermostaat (netwerk, stroom of toestel?). De Proliphix regelt zelf verder als hij nog stroom heeft.',
    off: 'Proliphix antwoordt weer', offTxt: 'De Proliphix-thermostaat antwoordt weer.' },
  { id: 'plx_low',   bit: 2,  repeatH: ALARM_PAUSE_H,
    on: 'Proliphix: laag-temperatuuralarm', onTxt: 'De Proliphix meldt een laag-temperatuuralarm (onder zijn ingestelde grens): vorstgevaar.',
    off: 'Proliphix: laag-temperatuuralarm voorbij', offTxt: 'Het laag-temperatuuralarm van de Proliphix is voorbij.' },
  { id: 'plx_off',   bit: 4,  repeatH: ALARM_PAUSE_H,
    on: 'Proliphix staat op OFF', onTxt: 'De Proliphix staat op Off: er is GEEN vorstbeveiliging. Zet hem terug op Heat (webpagina van de Proliphix, Status & Control).',
    off: 'Proliphix staat weer op Heat', offTxt: 'De Proliphix staat niet meer op Off.' },
  { id: 'plx_boot',  bit: 16, repeatH: 0,
    on: 'Proliphix is herstart', onTxt: 'De Proliphix is minder dan een uur geleden herstart: mogelijk een stroomonderbreking in het huis. Kijk na of zijn klok en schema nog kloppen (/advanced -> Proliphix-details).',
    off: null, offTxt: null }
];
function plxAlarmCheck(data) {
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
function sjalayNoDataCheck() {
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

// Huis niet meer opvolgen voor "geen data" (bv. controller definitief weg): Uitvoeren met de room-naam
// aanpassen in de regel hieronder.
function stopNoDataFor() {
  const house = 'NAAM_HIER';
  const rk = roomKey_(house) + '_';
  const props = PropertiesService.getScriptProperties();
  ['lastPost', 'name', 'nodata_active', 'nodata_last'].forEach(function (k) { props.deleteProperty(rk + k); });
}

// ---------- eenmalig uit te voeren ----------
function installTrigger() {   // maakt de uurlijkse "geen data"-trigger (verwijdert eerst een oude)
  ScriptApp.getProjectTriggers().forEach(function (t) {
    if (t.getHandlerFunction() === 'sjalayNoDataCheck') ScriptApp.deleteTrigger(t);
  });
  ScriptApp.newTrigger('sjalayNoDataCheck').timeBased().everyHours(1).create();
}
function testMail() {         // proefmail + vraagt eenmalig toestemming voor Mail
  alarmSend_('Vakantiehuizen alarm: proefmail', 'Dit is een proefmail van het alarmscript (' + alarmNow_() + ').\n\n' +
    'Grenzen: kamer ' + ALARM_SENSORS[0].limit + ' °C, boiler ' + ALARM_SENSORS[1].limit + ' °C, kelder ' + ALARM_SENSORS[2].limit + ' °C.');
}
function testAlarm() {        // simuleert kamer 2,5 / boiler 3,5 / kelder 1,5 °C voor huis "TEST": 3 alarmmails, wist daarna
  sjalayAlarmCheck({ room: 'TEST', d: 2.5, k: 3.5, E: 1.5 });
  resetAlarmState();
}
function resetAlarmState() {  // wist ALLE alarmtoestand (na tests); "geen data" start opnieuw bij de volgende POST
  PropertiesService.getScriptProperties().deleteAllProperties();
}

// ============================================================
// EENMALIG BIJ DE OVERSTAP NAAR v1.3 — Uitvoeren → archiveerEnNieuweKoppen
// (nodig omdat de kolomvolgorde verandert; zelfde werkwijze als ROOM-script v1.6)
// ============================================================
const ARCHIVE_NAME = "Archief v1.2";
function archiveerEnNieuweKoppen() {
  const ss    = SpreadsheetApp.getActiveSpreadsheet();
  const sheet = getLogSheet_();
  if (sheet.getFilter()) sheet.getFilter().remove();

  // 1. Kopie van het hele tabblad als archief (oude kolomindeling blijft leesbaar).
  //    v1.3a: overslaan als "Data" al leeg is (bv. tweede poging na een fout): dan is het archief er al.
  if (sheet.getLastRow() > HEADER_ROWS) {
    let naam = ARCHIVE_NAME;
    if (ss.getSheetByName(naam)) naam += " " + Utilities.formatDate(new Date(), "Europe/Brussels", "yyyy-MM-dd HH:mm");
    const archief = sheet.copyTo(ss).setName(naam);
    ss.setActiveSheet(archief);
    ss.moveActiveSheet(ss.getNumSheets());
    Logger.log("Archief gemaakt: " + naam + " (" + (sheet.getLastRow() - HEADER_ROWS) + " rijen)");
  } else {
    Logger.log("Data is al leeg: geen nieuw archief gemaakt.");
  }

  // 2. "Data" leegmaken (koppen en data), één lege rij laten staan; setupHeaders voegt rij 1 en 2 in.
  //    v1.3a: eerst vastzetten opheffen, anders weigert Sheets de rijen te verwijderen.
  sheet.setFrozenRows(0);
  sheet.setFrozenColumns(0);
  sheet.getRange(1, 1, sheet.getMaxRows(), sheet.getMaxColumns()).clear().clearDataValidations();
  if (sheet.getMaxRows() > 1) sheet.deleteRows(2, sheet.getMaxRows() - 1);

  // 3. Nieuwe koppen + keuzelijst (setupHeaders zet rij 1-2 en kolom A opnieuw vast)
  PropertiesService.getDocumentProperties().deleteProperty("rooms");
  setupHeaders();
  ss.setActiveSheet(sheet);
  Logger.log("Data leeggemaakt en koppen v1.3 gezet.");
}

// ============================================================
// SETUP — voer eenmalig uit via Uitvoeren → setupHeaders (ook na elke update met nieuwe kolommen)
// Bestaande data blijft staan: enkel rij 1 (titel) en rij 2 (koppen) worden vervangen.
// ============================================================
// ============================================================
// v1.5: KOLOMMEN HERSCHIKKEN — verplaatst de bestaande kolommen naar de nieuwe volgorde
// (gegevens blijven bewaard) en past de koppen, breedtes en notaties aan. Eenmalig;
// een tweede keer doet niets. doPost roept dit ook vanzelf aan als het nodig is.
// ============================================================
function needsReorder_(sheet) {
  if (sheet.getLastRow() < 2 || sheet.getRange(2, 1).getValue() !== COLUMNS[0].h) return false;   // geen koprij
  const kop = sheet.getRange(2, 1, 1, Math.min(sheet.getLastColumn(), NUM_COLS)).getValues()[0];
  for (let i = 0; i < NUM_COLS; i++) if (String(kop[i] || "") !== COLUMNS[i].h) return true;
  return false;
}
function herschikKolommen() {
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
    const ontbreekt = [];
    for (let i = 0; i < NUM_COLS; i++) {
      const c = COLUMNS[i];
      let pos = kop.indexOf(c.h);
      if (pos < 0 && c.old) pos = kop.indexOf(c.old);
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
    sheet.getRange("D1").setValue(TITLE + "  |  " + SpreadsheetApp.getActiveSpreadsheet().getUrl());
    const keuze = String(sheet.getRange(FILTER_CELL).getValue() || "ALL");
    applyRoomFilter_(sheet, keuze);
    Logger.log("Kolommen herschikt naar v1.5 (" + NUM_COLS + " kolommen)." +
      (ontbreekt.length ? " Niet gevonden (lege kolom ingevoegd): " + ontbreekt.join(", ") : ""));
  } finally {
    lock.releaseLock();
  }
}

function setupHeaders() {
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

  // Rij 1: A1 "Huisfilter →", C1 keuzelijst, D1 titel + URL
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
  rebuildRoomList();                         // keuzelijst uit de bestaande data (bv. "Sjalay")
  sheet.getRange(FILTER_CELL).setValue("ALL");
  Logger.log("Headers aangemaakt: " + NUM_COLS + " kolommen (A t/m BM). MAX_ROWS = " + MAX_ROWS);
}

// ============================================================
// TEST — simuleer een POST. Uitvoeren → test (Sjalay) of testYsermonde.
// Daarna de testrij(en) in het blad verwijderen.
// ============================================================
function test() {
  doPostTest_({
    room: "SJALAY", a: 3600, b: 1, c: 20, d: 20.4, e: 20.1, f: 58, g: 12.3, h: 0, i: 1, j: 40, k: 38.5,
    l: 72, m: 0, n: 0, o: 255, p: 128, q: 0, r: "P=10001000", s: 0, t: 1, u: -61, v: 142, w: 38, x: 2,
    y: 20.4, z: "POWERON", A: 7, B: 0, C: 3, D: 1, E: 14.2, F: null, G: null,
    H: 812, I: 0, J: 1, K: 1, pa: 2, wa: 2
  });
}
function testYsermonde() {
  doPostTest_({
    room: "YSERMONDE", a: 7200, b: 0, d: null, e: null, f: null, g: null, i: 0, k: null,
    u: -55, v: 150, w: 40, x: 0, z: "POWERON", A: 1, D: 0, J: 0, K: 0,
    pa: 0, pb: 412, pc: 412, pd: null, pe: null, pf: 1234.567, pg: 2345.678, ph: 0, pi: 0, pj: 1,
    pk: 380, pl: 2650, pm: 231.4, pn: null, po: null, pp: 1.85, pq: null, pr: null,
    ps: 456.789, pt: 261124230500, pu: 2, pv: 78, wa: 2
  });
}
// v1.4: simuleert Proliphix-alarmen voor huis "TEST" (Off + laag-temp + herstart + klok 20 min achter):
// 4 mails. Daarna resetAlarmState() en de testrij verwijderen.
function testPlxAlarm() {
  const loc = Utilities.formatDate(new Date(), ALARM_TZ, "yyyy-MM-dd'T'HH:mm:ss").split(/[-T:]/).map(Number);
  const ck = Date.UTC(loc[0], loc[1] - 1, loc[2], loc[3], loc[4], loc[5]) / 1000 - 20 * 60;
  doPostTest_({ room: "TEST", a: 100, d: 3.5, plx_ok: 1, plx_t: 3.5, plx_sp: 5.0, plx_st: 1, plx_tx: "volgt schema",
                plx_bu: 1234, plx_ck: ck, plx_al: 2 | 4 | 16 });
}
function doPostTest_(obj) {
  const result = doPost({ postData: { contents: JSON.stringify(obj) } });
  Logger.log(result.getContent());
}
