// Built-in Fly UK DASH-8-Q400 normal checklist. Source credited in the app.
static const char kFlyUkJson[] = R"json(
{
  "provider": "Fly UK",
  "title": "DASH-8-Q400 - NORMAL CHECKLIST",
  "credit": "Fly UK",
  "source": "https://flyuk.aero/assets/downloads/resources/checklists/UKV-PRD-DASH8%20Q400-CHECKLIST-V1.pdf",
  "sections": [
    {
      "name": "PRE FLIGHT FLOWS",
      "items": [
        {"challenge": "Verify Charts and Flight Plan"},
        {"challenge": "EFB Control Panel: Load Route, Pax, Cargo & Fuel"},
        {"challenge": "Calculate V SPEEDS"},
        {"challenge": ">> START SKYTRACK"}
      ]
    },
    {
      "name": "PRE START CHECKLIST",
      "items": [
        {"challenge": "PARKING BRAKE", "response": "SET"},
        {"challenge": "DOCUMENTATION", "response": "ON BOARD"},
        {"challenge": "DOORS", "response": "OPEN"},
        {"challenge": "BATTERIES (MSTR, MAIN, AUX, STDBY)", "response": "CHECK ON"},
        {"challenge": "MAIN BUS TIE", "response": "TIE"},
        {"challenge": "SAFETY EQUIPMENT", "response": "CHECKED"},
        {"challenge": "LANDING GEAR LIGHTS & PINS", "response": "CHECKED 3"},
        {"challenge": "ENGINE INTAKE DOORS", "response": "GREEN"},
        {"challenge": "CIRCUIT BREAKERS", "response": "CHECKED IN"},
        {"challenge": "ARCDU (RADIOS)", "response": "ON"},
        {"challenge": "FMS: DATA>SERVICES", "response": "ON>ACCEPT>REQUEST GPU"},
        {"challenge": "MFD2", "response": "CHECK DC EXT POWER"},
        {"challenge": "MFD1", "response": "SYS, press DOORS > SYS"},
        {"challenge": "MFD2", "response": "NAV > SYS"},
        {"challenge": "PRESSURIZATION PANEL", "response": "SET LDG ALT"},
        {"challenge": "ENGINE START 1 & 2", "response": "NORM"},
        {"challenge": "PACKS", "response": "AUTO"},
        {"challenge": "RECIRC FAN", "response": "ON"},
        {"challenge": "BLEEDS / BLEED AIR", "response": "OFF / MIN"},
        {"challenge": "TEMP CONTROL", "response": "AS REQUIRED"},
        {"challenge": "PASSENGER SIGNS", "response": "ON"},
        {"challenge": "EMERGENCY LIGHTS", "response": "ARMED"},
        {"note": "Start Boarding"},
        {"challenge": "DEMISTERS / SIDE VENTS", "response": "OPEN"},
        {"challenge": "NOSE STEERING", "response": "OFF"},
        {"challenge": "FLIGHT / TAXI SWITCH", "response": "TAXI"},
        {"challenge": "YAW DAMPER & HDG", "response": "ON"},
        {"challenge": "ANTI SKID SWITCH", "response": "ON"},
        {"challenge": "CONTROL LOCK", "response": "ON"},
        {"challenge": "POWER LEVERS", "response": "DISC"},
        {"challenge": "CONDITION LEVERS", "response": "FUEL OFF"},
        {"challenge": "TRIMS (3x)", "response": "SET"},
        {"challenge": "ARCDU", "response": "SET ATIS- & GND FREQ."},
        {"note": "Check ATIS"},
        {"challenge": "ALTIMETER & STDBY ALTM", "response": "SET QNH"},
        {"challenge": "FMS: FPL", "response": "enter ROUTE"},
        {"challenge": "FMS: FPL>MENU", "response": "enter SID & STAR"},
        {"challenge": "FMS: FUEL", "response": "enter FUEL"},
        {"note": "Request Clearance"},
        {"challenge": "TRANSPONDER", "response": "enter SQUAWK"},
        {"challenge": "POWER LEVER", "response": "PRESS TO/GA BUTTON"},
        {"challenge": "NAV SOURCE", "response": "FMS1"},
        {"challenge": "HEADING BUG", "response": "SET RWY HEADING"},
        {"challenge": "ALTITUDE BUG", "response": "SET ALTITUDE + PRESS ALT SEL"},
        {"challenge": "MDA", "response": "SET ACCELERATION ALTITUDE"},
        {"challenge": "SPEED BUG", "response": "SET V SPEEDS"},
        {"challenge": "ARCDU", "response": "SET NAVAID FREQUENCIES"},
        {"challenge": "DOORS", "response": "CLOSE"},
        {"challenge": "MFD1", "response": "NAV"},
        {"challenge": "CABIN REPORT", "response": "RECIEVED"}
      ]
    },
    {
      "name": "STARTUP CHECKLIST",
      "items": [
        {"note": "Request Pushback & Startup"},
        {"challenge": "ANTI-COLLISION LIGHTS", "response": "RED"},
        {"challenge": "APU BLEED", "response": "OFF"},
        {"note": "GND-Crew: Call for Pushback"},
        {"note": "Clear on two - starting engine two..."},
        {"challenge": "ENGINE START SELECTOR", "response": "ENGINE #2"},
        {"challenge": "ENGINE START", "response": "PUSH"},
        {"challenge": "CONDITION LEVER #2", "response": "FUEL ON"},
        {"challenge": "ITT MAX 920°C, NH >64.2%, OIL PRESS > 44psi", "response": "CHK"},
        {"challenge": "ENG OIL PRESS WARNING LIGHT", "response": "OFF"},
        {"note": "Engine two stabilized..."},
        {"note": "repeat for Engine One"},
        {"challenge": "START SELECT SW / LIGHT", "response": "NEUTRAL / OUT"},
        {"challenge": "EXT POWER / APU", "response": "OFF"},
        {"challenge": "FMS: DATA>SERVICES", "response": "CANCEL GPU"},
        {"challenge": "after Pushback BRAKES", "response": "SET"}
      ]
    },
    {
      "name": "AFTER START CHECKLIST",
      "items": [
        {"challenge": "EXTERNAL POWER & APU", "response": "OFF"},
        {"challenge": "MAIN BUS TIE", "response": "OFF"},
        {"challenge": "ELECTRICAL PANELS", "response": "CHECKED"},
        {"challenge": "CONDITION LEVERS", "response": "MAX"},
        {"challenge": "AUTOFEATHER", "response": "SELECTED"},
        {"challenge": "AUX FUEL PUMPS", "response": "ON"},
        {"challenge": "STBY HYDR PRESS & PTU CNTRL", "response": "ON"},
        {"challenge": "FLAPS & SPEEDS", "response": "X-CHECKED & CHECKED"},
        {"challenge": "RUDDER", "response": "FULL TRAVEL"},
        {"challenge": "NOSE STEERING", "response": "ON"},
        {"challenge": "PFD MFD ED", "response": "CHECKED"},
        {"challenge": "BLEEDS", "response": "ON / MINIMUM"},
        {"challenge": "DE-ICE PRESSURE", "response": "CHECKED"},
        {"challenge": "ICE PROTECTION", "response": "TEST / AS REQUIRED"},
        {"challenge": "TRANSPONDER, TCAS", "response": "ALT, ON"},
        {"note": "Request Taxi Clearance"},
        {"challenge": "TAXI LIGHTS", "response": "ON"}
      ]
    },
    {
      "name": "TAXI CHECKLIST",
      "items": [
        {"challenge": "PARKING BRAKE", "response": "RELEASED"},
        {"challenge": "FLIGHT CONTROLS", "response": "CHECKED"},
        {"challenge": "TAKE-OFF POWER", "response": "NTOP or RDC"},
        {"challenge": "FLIGHT INSTRUMENTS", "response": "CHECKED"},
        {"challenge": "TAKE-OFF WARNING", "response": "TESTED"},
        {"challenge": "CONTROL LOCK", "response": "OFF"},
        {"challenge": "BRAKES", "response": "TEST"},
        {"challenge": "CABIN CREW", "response": "SEATS FOR TAKE-OFF PLEASE"}
      ]
    },
    {
      "name": "BEFORE TAKE-OFF CHECKLIST",
      "items": [
        {"challenge": "PARKING BRAKE", "response": "SET"},
        {"challenge": "PITOT STATIC HEATERS", "response": "ON"},
        {"challenge": "DE-ICE", "response": "AS REQUIRED"},
        {"challenge": "FLIGHT-TAXI SWITCH", "response": "FLIGHT"},
        {"challenge": "AUTOPILOT: HDG", "response": "PRESS 2X TO RESET FD"},
        {"challenge": "CAUTION PANEL", "response": "CHECK CLEAR"},
        {"challenge": "PFD", "response": "GA, HDG, ALT SEL SHOWING"},
        {"note": "Request Take-Off Clearance"},
        {"challenge": "TRANSPONDER", "response": "ON"},
        {"challenge": "LANDING LIGHTS", "response": "ON"},
        {"challenge": "TAXI LIGHTS", "response": "OFF"},
        {"challenge": "ANTI COLLISION LIGHTS", "response": "WHITE"},
        {"challenge": "HDG BUG", "response": "RWY HDG"}
      ]
    },
    {
      "name": "TAKE-OFF CHECKLIST",
      "items": [
        {"challenge": "POSITIVE RATE OF CLIMB", "response": "TOUCH BRAKES"},
        {"challenge": "LANDING GEAR", "response": "RETRACT"},
        {"challenge": "At 1'000FT AGL", "response": "FLAPS 0°"},
        {"challenge": "AUTOPILOT", "response": "ENGAGE"},
        {"challenge": "AUTOPILOT", "response": "IAS > SET CLIMB SPEED"},
        {"challenge": "CONDITION LEVERS", "response": "900"},
        {"challenge": "BLEEDS", "response": "NORM"},
        {"challenge": "AUTOPILOT", "response": "NAV"}
      ]
    },
    {
      "name": "CLIMB-OUT CHECKLIST",
      "items": [
        {"challenge": "STBY HYDR PRESS & PTU CNTRL", "response": "OFF"},
        {"challenge": "AUX FUEL PUMPS", "response": "OFF"},
        {"challenge": "AUTOFEATHER", "response": "OFF"},
        {"challenge": "ICE PROTECTION", "response": "AS REQUIRED"},
        {"challenge": "WX RADAR", "response": "ON"},
        {"challenge": "ARCDU", "response": "CHIME (Cabin Crew Released)"},
        {"challenge": "ALTIMETER & STDBY ALTM", "response": "SET STD QNH"},
        {"note": "Passing 10'000 ft"},
        {"challenge": "LANDING LIGHTS", "response": "OFF"},
        {"challenge": "SEATBELT SIGNS", "response": "OFF"}
      ]
    },
    {
      "name": "CRUISE",
      "items": [
        {"challenge": "CONDITION LEVERS", "response": "850"},
        {"challenge": "POWER LEVERS", "response": "SET 240 – 260 KTS"},
        {"challenge": "INSTRUMENTS", "response": "OBSERVE"}
      ]
    },
    {
      "name": "DESCENT PREPARATION CHECKLIST",
      "items": [
        {"note": "Descent Planning:"},
        {"challenge": "TOD Point", "response": "Current Altitude X 3"},
        {"challenge": "ROD (Rate Of Descent)", "response": "Half Groundspeed X 10"},
        {"challenge": "ALTITUDE BUG", "response": "SET, ALT SEL"},
        {"challenge": "PRESSURIZATION", "response": "SET"},
        {"challenge": "GWPS FLAPS SELECTOR", "response": "SET AS REQUIRED"},
        {"challenge": "V-SPEEDS, MSA, MDA/DH", "response": "SET"},
        {"challenge": "APPROACH BRIEFING", "response": "COMPLETE"}
      ]
    },
    {
      "name": "DESCENT CHECKLIST",
      "items": [
        {"challenge": "AUTOPILOT", "response": "V/S"},
        {"challenge": "PITCH WHEEL", "response": "- 1800 fpm"},
        {"challenge": "POWER LEVERS", "response": "230 KTS"},
        {"note": "passing 10'000 ft"},
        {"challenge": "LANDING LIGHTS", "response": "ON"},
        {"challenge": "SEAT BELT SIGNS", "response": "ON"},
        {"challenge": "ICE PROTECTION", "response": "AS REQUIRED"},
        {"note": "passing TA (Transition Altitude)"},
        {"challenge": "ALTIMETER & STDBY ALTM", "response": "SET LOCAL QNH"},
        {"challenge": "APPROACH NAVAIDS / ILS", "response": "SET"}
      ]
    },
    {
      "name": "APPROACH CHECKLIST",
      "items": [
        {"challenge": "ALTIMETERS", "response": "SET"},
        {"challenge": "FUEL TRANSFER", "response": "OFF"},
        {"challenge": "AUX FUEL PUMPS", "response": "BOTH ON"},
        {"challenge": "STBY HYDR PRESS & PTU CNTRL", "response": "OFF"},
        {"challenge": "CAUTION PANEL", "response": "CHECKED"},
        {"challenge": "POWER LEVERS", "response": "180 KTS (25% TQ)"},
        {"challenge": "CABIN CLEAR", "response": "NOTIFICATION RECIEVED"},
        {"note": "10 NM from Destination"},
        {"challenge": "FLAPS", "response": "FLAPS 5° < 200 KTS"},
        {"challenge": "POWER LEVERS", "response": "160 KTS (20% TQ)"},
        {"challenge": "ICE PROTECTION", "response": "AS REQUIRED"},
        {"challenge": "TAXI LIGHTS", "response": "ON"},
        {"challenge": "CABIN CREW", "response": "SEATS FOR LANDING"},
        {"challenge": "AUTOPILOT", "response": "APPR"},
        {"note": "5 NM from Destination"}
      ]
    },
    {
      "name": "LANDING CHECKLIST",
      "items": [
        {"challenge": "LANDING GEAR", "response": "DOWN, 3 GREEN"},
        {"challenge": "FLAPS", "response": "SET & CHECKED"},
        {"challenge": "CONDITION LEVERS", "response": "MAX"},
        {"challenge": "BLEEDS", "response": "MIN, AS REQUIRED"},
        {"challenge": "POWER LEVERS", "response": "MAINTAIN Vapp (15% TQ)"},
        {"challenge": "AUTOPILOT", "response": "OFF (at Decision Height)"}
      ]
    },
    {
      "name": "AFTER LANDING CHECKLIST",
      "items": [
        {"challenge": "LANDING LIGHTS", "response": "OFF"},
        {"challenge": "ANTI-COLLISION LIGHTS", "response": "RED"},
        {"challenge": "FLIGHT-TAXI SWITCH", "response": "TAXI"},
        {"challenge": "CONTROL LOCK", "response": "ON"},
        {"challenge": "FLAPS", "response": "RETRACTED"},
        {"challenge": "AUX FUEL PUMPS", "response": "OFF"},
        {"challenge": "ICE PROTECTION", "response": "ALL OFF / WINDHIELD ON"},
        {"challenge": "MAIN BUS TIE", "response": "TIE"},
        {"challenge": "YAW DAMPER", "response": "OFF"},
        {"challenge": "PITOT STATIC HEATERS", "response": "OFF"},
        {"challenge": "TRANSPONDER / TCAS", "response": "STD BY"},
        {"challenge": "WX RADAR", "response": "OFF"},
        {"note": "taxi to Gate..."}
      ]
    },
    {
      "name": "PARKING CHECKLIST",
      "items": [
        {"challenge": "TAXI LIGHTS", "response": "OFF (before arriving at gate)"},
        {"challenge": "PARKING BRAKE", "response": "SET"},
        {"challenge": "CONDITION LEVERS", "response": "START FEATHER"},
        {"challenge": "STBY HYDR PRESS & PTU CNTRL", "response": "OFF"},
        {"challenge": "POWER LEVERS", "response": "DISC"},
        {"challenge": "NOSE STEERING", "response": "OFF"},
        {"challenge": "BLEEDS", "response": "MIN / OFF"},
        {"challenge": "GPU / APU", "response": "AS REQUIRED"},
        {"challenge": "CONDITION LEVERS", "response": "FUEL OFF"},
        {"challenge": "SEATBELT SIGNS", "response": "OFF"},
        {"challenge": "LIGHTS", "response": "AS REQUIRED"},
        {"challenge": "MFD1", "response": "SYS > DOORS"},
        {"challenge": "MFD2", "response": "SYS"},
        {"challenge": "DOORS", "response": "OPEN"},
        {"note": "Deboarding"},
        {"challenge": "BATTERIES", "response": "AS REQUIRED"},
        {"challenge": "FMS", "response": "NOTE FLIGHT TIMES AND FUEL USED"},
        {"note": ">> SKYTRACK – PIREP FILED !"}
      ]
    },
    {
      "name": "ABBREVIATIONS",
      "items": [
        {"ref": "PFD = Primary Flight Display"},
        {"ref": "MFD = Multi Function Display"},
        {"ref": "ARCDU = Audio and Radio Control Display Unit"},
        {"ref": "EICAS = Engine Indication and Crew Alerting System"}
      ]
    }
  ]
}

)json";
