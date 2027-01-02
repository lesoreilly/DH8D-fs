# Features in this build that are not in RC-12.3

This list is for the aircraft source on this branch, compared with RC-12.3 (`741fd62`, package 0.6.26). How to use each item is in [feature-manual.md](feature-manual.md). Checklist file format is in [efb-checklist.md](efb-checklist.md).

The saved Flight Planner default is still SimBrief, so a tablet that has never changed that choice keeps the SimBrief path.

## Tablet hide

- Click the round ball where the mount arm meets the side panel, or the wall plate under that ball, to hide the tablet, screen, rim, and mount arm. Click that plate again to show them. The tablet returns to the same place on the mount, and the screen and touch work again. The click works like the column-base click that hides and shows a control wheel.

## Tablet layout

- The desktop shortcut named This tablet is gone.
- Home shortcuts sit in rows from the top left, with a blank row between groups:
  - Light mode or Dark mode, Settings, Throttle calibration
  - Failures & Maintenance, System study, Calculations, Ground Services & Panel States
  - Route, Load and Balance, Take-off and Landing Speeds, Kneeboard, Charts, Checklist
- On MSFS 2020, Charts is left out of that last row and the other shortcuts stay in order.
- The Start menu rail opens Route where RC-12.3 opened SimBrief. The Start tiles include Checklist.
- The task bar has 13 fixed slots. A fresh settings file fills them, left to right: Settings, Throttle calibration, Failures & Maintenance, System study, Calculations, Ground Services & Panel States, Route, Load and Balance, Take-off and Landing Speeds, Kneeboard, Charts, Checklist, and one empty slot.
- Settings > Personalization > Task bar sets each slot to Empty or one app. The app list is alphabetical. Choosing an app that is already in another slot clears that other slot. The slots are saved as `task1` through `task13` in `dh8d_efb.cfg`. A saved file with no task keys keeps the default slots.
- On MSFS 2020 a Charts slot draws empty, because Charts stays hidden.

## Route and Flight Planner

- The former SimBrief app is named Route on the home shortcut, the Start menu, the rail, and the window title.
- Settings > Accounts > Sources has Flight Planner. The list is SimBrief, then MSFS 2024. The saved default is SimBrief.
- On MSFS 2020, MSFS 2024 is greyed and SimBrief stays available. The tablet, the toolbar, and FMS Dispatch stay on SimBrief.
- With Flight Planner set to SimBrief, Route still shows Flight, Load sheet, and Briefing (OFP).
- With Flight Planner set to MSFS 2024, Route shows only the Flight tab. That tab imports the simulator flight planner, shows the imported airports, runways, SID, STAR, approach, cruise, and enroute legs, and sends the imported route to the FMS. The planner route has no fuel, weights, winds, or alternate.
- Send Route To Avionics in the simulator also stores that planner route when Flight Planner is MSFS 2024.
- The same planner load resolves airports, fixes, airways, SID, STAR, and approach against the FMS nav database. A visual departure or visual approach pattern, a fix that is missing and has no planner position, an airway that does not join, or a SID, STAR, or approach that does not match the runway can stay off the plan. The status line names those items.

## Charts

- Charts is on the home shortcuts, the Start tiles, and the default task bar on MSFS 2024. RC-12.3 left Charts hidden, and opening it answered `Charts: not on this tablet yet.`
- On MSFS 2020 Charts stays hidden and that same message remains.
- The pilot searches an airport ICAO. Origin and Destination sit beside Search and use the loaded route: the imported planner route when Flight Planner is MSFS 2024, or the SimBrief OFP when Flight Planner is SimBrief.
- If the airport field is empty and a SimBrief OFP is loaded, Charts fills the origin, or the destination when the origin is empty, and searches that airport.
- Category buttons wrap onto further rows. The chart list scrolls. The viewer has Day and Night, Full, List, page steps, Next view when a chart has more than one image, pan, zoom, and Fit. List returns to the chart list. Day or Night is saved.
- Settings > Accounts > Sources lists Charts source as LIDO, the simulator Charts API. On MSFS 2020 that choice is greyed.
- Chart images stay in memory.

## Accounts, sources, and privacy

- Settings > Accounts keeps the SimBrief user name or pilot ID, with Hide and Show. Hide draws `********`. The hidden state is saved. The Route page has the same Hide and Show while Flight Planner is SimBrief.
- The toolbar Data link SimBrief ID field is masked, with Show and Hide.
- Settings > Accounts shows Hoppie logon as a status only: not set, data link off, set with no answer from the network, or set. The code is entered on the toolbar or the FMS.
- Settings > Accounts > Sources holds Flight Planner, Charts source, and Checklist provider.
- Those three choices are saved for the livery loaded now and restored when that livery loads. An older settings file that only has the global `fp_src` still loads: that value is used until the livery has its own entry.

## Checklist

- Checklist is a tablet app on the home shortcuts, the Start tiles, and the default task bar.
- The built-in list is the Fly UK DASH-8-Q400 normal checklist. The app shows that credit and the source URL. Settings > About and `CREDITS.md` name the same source.
- The checklist text is a little larger and bold. The crew ticks checklist items. Clear All clears the ticks on the current checklist only. Prev and Next sit under the Sections list and change section. The up and down arrows and Mark sit to the left of Clear All. The arrows move the focus bar between checklist items. Mark checks off the focused item and moves on. A long section has a scroll bar. After the last item, Next on the complete line marks every item in the current checklist complete and opens the next section. The section list and that page title read Abbreviations / Reset. That page has no complete line. Clear All, the arrows, and Mark are greyed out there. Ready for Turnaround on that page clears every checklist tick and puts the focus back on the first checklist item. Header and note lines have no tick box and are drawn as a bar in the same accent colour as Mark. On the green theme that bar is green. They are not counted.
- Extra lists are JSON or CSV files in the aircraft work folder `checklists`. Settings > Accounts > Reload files reads that folder again. A file whose provider is Fly UK replaces the built-in list. Any other provider name is added to the provider list.
- Settings > Accounts > Checklist provider picks the list. The choice is kept for the livery.
- Two PRE FLIGHT FLOWS lines use tablet wording: Verify Charts and Flight Plan, and EFB Control Panel: Load Route, Pax, Cargo & Fuel.

## OFP controls, Kneeboard, and the toolbar

- While Flight Planner is MSFS 2024, Load and Balance greys From OFP, and Take-off and Landing Speeds greys the takeoff From OFP button. Fetch, Plan only, load, and performance apply also refuse. Fuel target -> Ground still copies the block fuel already on the load plan.
- While Flight Planner is SimBrief, those OFP controls stay as on RC-12.3.
- While Flight Planner is MSFS 2024, Kneeboard shows Flight summary and hides the SimBrief OFP sheet. The summary header uses the imported origin and destination. If no planner route has been imported, the header shows `DH8D-fs`. Load numbers still come from Load and Balance. Speeds still come from the performance inputs.
- While Flight Planner is SimBrief, both Kneeboard sheets stay, and the summary header keeps the SimBrief callsign, origin, and destination.
- The toolbar Data link tab shows one route card, chosen by Flight Planner. SimBrief keeps the RC-12.3 card. MSFS 2024 shows Route from Sim: Import Route, then Send the route to the FMS, or Route to FMS 1 and Route to FMS 2 when the two units are independent. Send stays off until a route is imported.
- An open toolbar picks up a Flight Planner change. If Data link still shows the other card after a flight reload, close and reopen the toolbar panel.
- Hoppie data link and Flight number on that tab are unchanged.

## FMS

- FPL UPLINK follows Flight Planner. These doors still open that page:
  - S/W 3000 FPL, while the plan is empty: DISPATCH, then RTE
  - S/W 3000 FPL MENU 2/3: DATALINK RTE
  - S/W 2000 FPL MENU 2/3: DATALINK RTE
  - AFIS MENU: FPL
- When Flight Planner is MSFS 2024, REQUEST reads the simulator planner route and LOAD writes it into the FMS. A missing planner route shows `NO PLANNER RTE`. A route with no airports shows `NO AIRPORTS`.
- When Flight Planner is SimBrief, REQUEST and LOAD stay the SimBrief fetch and load.
- S/W 3000 FPL MENU 1/3, REQUEST ATC RTE, uses DATALINK SETUP, ATC RTE: CPDLC or SIM. Right key 3 toggles it. The saved default is CPDLC.
  - CPDLC keeps the RC-12.3 request.
  - SIM, on MSFS 2024, reads the simulator planner route and loads it on the FMS that pressed the key. Success flashes `PLANNER RTE LOADED`.
  - MSFS 2020 keeps ATC RTE on CPDLC. The toggle flashes `SIM RTE NOT ON MSFS 2020`.
- Adding ATC RTE changes the saved FMS settings size, so an older FMS save does not restore SETTINGS until the FMS saves again.

## Remote tablet

- Settings > Display can serve the tablet on the local network. The default is off, port 6767. The choice is stored in `work/dh8d_efb.cfg` as `web_on` and `web_port`.
- The sim PC runs `native/tablet-server/server.js`. That program listens on the LAN. The iPad opens `http://<PC address>:<port>` and sees the same tablet screen. Taps and wheel events go back to the tablet.
- This is separate from the Web CDU export.

## Web CDU export

- Both FMS CDU screens can be published for a browser CDU. Browser keys go into the same FMS key queue as the cockpit keys.
- The FMS has a WEBSOCKETS page with export on or off, IP, and port. Defaults are export on, `127.0.0.1`, and port `8088`. The choice is stored in `work/dh8d_ws.cfg`.
- S/W 2000: DATA, MAINT, then WEBSOCKETS on the right of the first row. MAINT LOG stays on the next right key.
- S/W 3000: DATA, MAINT, then WEBSOCKETS on the second left key. MAINT LOG stays on the first right key.
- The aircraft bridge still answers the RC-12.3 nav search, and it also carries the Web CDU screen and key traffic.
- A browser request for an update republishes both screens even when the text has not changed.
- The browser face itself is not in this aircraft source.

## Reference files

These files are in `docs/` on this branch. They are not on RC-12.3.

- `lvars-and-avars.md`, `lvars-and-avars.csv`, and `lvars-and-avars.pdf`: the RC-12.3 LVAR and A Var list, with the two toolbar route variables this features work publishes.
- `efb-checklist.md` and the sample lists in `docs/checklists/`.
- This comparison and `feature-manual.md`.

## MSFS 2020

The 2020 package is still built from this source. Charts stay unavailable. Flight Planner MSFS 2024 is unavailable. REQUEST ATC RTE stays on CPDLC. Checklist, the home rows, the task-bar slots, the SimBrief ID hide, and the Web CDU export are in the same source.
