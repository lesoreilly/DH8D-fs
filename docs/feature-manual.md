# Feature manual

Short steps for each feature that this build adds on top of RC-12.3. The full list is in [features-vs-12.3.md](features-vs-12.3.md). Checklist files are in [efb-checklist.md](efb-checklist.md).

Home flight simulation only. Not for real-world flying.

## Home shortcuts

1. Open the tablet home screen.
2. Tap a shortcut. The first row is Light mode or Dark mode, Settings, and Throttle calibration. The next group is Failures & Maintenance, System study, Calculations, and Ground Services. The last group is Route, Load and Balance, Take-off and Landing Speeds, Kneeboard, Charts, and Checklist.
3. On MSFS 2020 the Charts shortcut is absent. The other shortcuts stay in the same order.

## Task bar

1. The bar under the desktop has 13 slots. A fresh tablet fills them with Settings through Checklist, and leaves the last slot empty.
2. Tap a filled slot to open or bring forward that app. An empty slot does nothing.
3. To change the bar, open Settings > Personalization > Task bar. Pick Slot 1 through Slot 13. Choose Empty or an app. The names are alphabetical.
4. If you pick an app that is already on the bar, it moves to the slot you chose and the old slot becomes empty.
5. On MSFS 2020, Charts cannot be placed, and a Charts slot saved on MSFS 2024 draws empty.

## Flight Planner

1. Open Settings > Accounts > Sources.
2. Set Flight Planner to SimBrief or MSFS 2024. The list shows SimBrief first. A new tablet starts on SimBrief.
3. On MSFS 2020, MSFS 2024 is greyed. Leave SimBrief selected.
4. The choice is kept for the livery you are flying. Load another livery to use that livery's own choice.
5. Change this before you fetch or import a route. Route, Charts Origin and Destination, Kneeboard, the toolbar Data link card, and FMS Dispatch all follow it.

## Route, SimBrief

1. Leave Flight Planner on SimBrief.
2. Open Route. Enter the SimBrief user name or pilot ID if it is not already set, then tap Fetch latest OFP.
3. Use Load sheet and Briefing (OFP) as before. Send the route to the FMS from the Flight tab.
4. To hide the ID on the tablet, tap Hide. The ID shows as `********`. Tap Show to read or edit it again.

## Route, MSFS 2024 planner

1. In MSFS 2024, build the flight in the simulator flight planner.
2. Set Flight Planner to MSFS 2024.
3. Open Route. The page shows only the Flight tab.
4. Tap Import Route. The status line shows the airports, or says that the planner has no route.
5. Read the Flight card: airports, runways, SID, STAR, approach, cruise, and the enroute legs. The first 12 legs are listed. The planner route has no fuel, weights, winds, or alternate.
6. Tap Send the route to the FMS. If FMS 1 and FMS 2 are independent, use Route to FMS 1 or Route to FMS 2.
7. If the status line names a fix, airway, SID, STAR, approach, or visual pattern, that item was left off the FMS plan. Check the FMS flight plan and add what you need by hand.
8. Send Route To Avionics in the simulator also stores the planner route on the tablet. Import Route reads the planner directly.

## Charts

1. On MSFS 2024, open Charts from the home shortcut, the Start tile, or the task bar.
2. Type an airport ICAO and tap Search. Or tap Origin or Destination to search the matching airport of the loaded route.
3. Flight Planner MSFS 2024 uses the imported planner route. Flight Planner SimBrief uses the loaded SimBrief OFP. If that airport is missing, Charts says so and leaves the airport field as it was.
4. If the airport field is empty and a SimBrief OFP is loaded, Charts fills the origin, or the destination when the origin is empty.
5. Tap a category, or All. Tap a chart in the list. Scroll the list with Up, Down, the scrollbar, a drag, or the wheel.
6. Use Day or Night, Full, List, `<` and `>`, and Next view when the chart has more than one image. List returns to the chart list. Hold and drag to pan. Use the wheel or `-` and `+` to zoom. Fit resets the view.
7. Day or Night is kept for the next flight.
8. On MSFS 2020, Charts stays hidden.

## Charts source

1. Open Settings > Accounts > Sources.
2. Charts source is LIDO, the charts that come with the simulator.
3. On MSFS 2020 that choice is greyed, because Charts is not on that tablet.
4. The choice is kept for the livery you are flying.

## Checklist

1. Open Checklist from the home shortcut, the Start tile, or the task bar.
2. The built-in list is the Fly UK normal checklist. The app shows the provider, the credit, and the source.
3. The checklist text is a little larger and bold. Tap a checklist item to tick it. A header or note line, such as Start Boarding, has no tick box and is drawn as a bar. The bar uses the same accent colour as Mark. On the green theme that bar is green. Reference lines are read only.
4. Prev and Next, under the Sections list, change section. The up and down arrows and Mark sit to the left of Clear All. The arrows move the focus bar between checklist items. Mark checks off the focused item and moves on. A long section has a scroll bar. After the last item, Next on the complete line marks every item in the current checklist complete and opens the next section. Clear All clears the ticks on the current checklist only. The section list and that page title read Abbreviations / Reset. That page has no complete line. Clear All, the arrows, and Mark are greyed out there. Ready for Turnaround on that page clears every checklist tick and puts the focus back on the first checklist item. The count at the top right is ticked checklist items over checklist items. Header lines are not counted.
5. To use another list, put the JSON or CSV file in the work `checklists` folder, then open Settings > Accounts and tap Reload files. Choose the provider on that same Accounts page.
6. The provider is kept for the livery you are flying.
7. Folder paths and the file format are in [efb-checklist.md](efb-checklist.md).

## SimBrief ID on Accounts and the toolbar

1. Open Settings > Accounts. Enter the SimBrief user name or pilot ID.
2. Tap Hide to mask it as `********`. Tap Show before you edit it.
3. On the toolbar, open DH8D-fs > Data link. The SimBrief ID field starts masked. Tap Show to read it, then Hide to mask it again. Save still stores the ID.
4. Hoppie logon is not shown on Accounts. Accounts only says whether the code is not set, data link is off, set with no answer, or set. Enter the code on the toolbar Data link tab or on the FMS DATALINK page.

## Load, performance, and Kneeboard in MSFS 2024 planner mode

1. Set Flight Planner to MSFS 2024.
2. On Load and Balance, From OFP is greyed. Enter passengers, cargo, and fuel yourself, or use the other load controls. Fuel target -> Ground still sends the block fuel already on the load plan to Ground Services.
3. On Take-off and Landing Speeds, the takeoff From OFP button is greyed. Fill the performance page yourself.
4. Open Kneeboard. Flight summary stays. The header shows the imported origin and destination, for example `CYOW - CYTZ`. If you have not imported a route, the header shows `DH8D-fs`.
5. The SimBrief OFP sheet is hidden in this mode.
6. Set Flight Planner back to SimBrief to use the OFP buttons and both Kneeboard sheets again.

## Toolbar Data link

1. Open the simulator toolbar and choose DH8D-fs > Data link.
2. With Flight Planner on SimBrief, the SimBrief card is the one on RC-12.3: get the flight plan, load payload and fuel, plan only, performance, and send to the FMS.
3. With Flight Planner on MSFS 2024, the card is Route from Sim. Tap Import Route. The status line shows the airports after the import.
4. If FMS 1 and FMS 2 are synced, tap Send the route to the FMS. If they are independent, use Route to FMS 1 or Route to FMS 2. Those buttons stay off until a route is imported.
5. If the card does not match Flight Planner after you reload the flight, close the toolbar panel and open it again.
6. Hoppie data link and Flight number on this tab are unchanged.

## FMS Dispatch

1. Set Flight Planner on the tablet first.
2. Open FPL UPLINK from DISPATCH on an empty S/W 3000 plan, from DATALINK RTE, or from AFIS FPL.
3. Tap REQUEST.
4. With Flight Planner on SimBrief, REQUEST fetches the SimBrief plan, as on RC-12.3. When STATUS is RECEIVED, tap LOAD twice.
5. With Flight Planner on MSFS 2024, REQUEST reads the simulator planner. STATUS shows RECEIVED when the route has airports. Tap LOAD twice to write it into the FMS.
6. `NO PLANNER RTE` means the planner has no route. `NO AIRPORTS` means the planner route has no origin and destination. Build or send the planner route, then REQUEST again.
7. After a planner load, check the FMS plan for any item the status line said was left off.

## REQUEST ATC RTE

1. On S/W 3000, open DATA, then ACARS, then SETUP. DATALINK SETUP shows ATC RTE on the right. The saved default is CPDLC.
2. Tap the right key beside ATC RTE to switch CPDLC and SIM.
3. Leave CPDLC to keep REQUEST ATC RTE on the RC-12.3 clearance request. An empty CPDLC still flashes `NO CPDLC CONNECTION`.
4. Set SIM, build the route in the MSFS 2024 flight planner, then open FPL MENU 1/3 and tap REQUEST ATC RTE. The FMS that pressed the key loads the planner route. Success flashes `PLANNER RTE LOADED`.
5. On MSFS 2020 the toggle flashes `SIM RTE NOT ON MSFS 2020` and ATC RTE stays CPDLC.
6. After the first flight with this build, open the FMS settings once and let the FMS save, so a later load restores SETTINGS.

## Remote tablet

1. On the sim PC, start `native/tablet-server/start.cmd`, or `node native/tablet-server/server.js`. Leave that window open.
2. On the tablet, open Settings > Display. Turn Serve the tablet on. The port defaults to 6767.
3. On the iPad, open `http://` plus the sim PC address and the port, for example `http://192.168.1.20:6767`. The page shows the same 1536 x 1024 tablet screen. A tap or a wheel on that page goes back to the tablet.
4. The iPad and the sim PC must be on the same network. Allow the port through the PC firewall if the page does not open.
5. Turn Serve the tablet off when the iPad should not see the screen. The choice and the port are kept with the other tablet settings.

## Web CDU

1. Start the browser CDU program and leave it listening. The aircraft default is `127.0.0.1` port `8088`.
2. On the FMS, open the WEBSOCKETS page.
   - S/W 2000: DATA, MAINT, then the first right key, WEBSOCKETS.
   - S/W 3000: DATA, MAINT, then the second left key, WEBSOCKETS.
3. EXPORT is ON by default. Tap the left key beside ON or OFF to change it. The FMS flashes `EXPORT ON` or `EXPORT OFF`.
4. To change the address, put the cursor on IP ADDRESS or PORT, type the value, and press Enter. Use an IPv4 address, or `localhost` for `127.0.0.1`. The port is 1 to 65535.
5. With export on and the browser CDU connected, both FMS screens appear in the browser. A key in the browser does the same as the matching cockpit key.
6. Turn export off when you do not want the screens published. The choice is kept in the aircraft work file.
7. MAINT LOG stays where it was on RC-12.3.

## Hide the tablet

1. Click the round ball where the mount arm meets the side panel, or the wall plate under that ball. The tablet, screen, rim, and mount arm hide.
2. Click that same plate again to show the tablet. It returns to the mount, and the screen and touch work again.
3. This is the same kind of click as the column base that hides and shows a control wheel.

## Variable list

1. Open `docs/lvars-and-avars.md`, `docs/lvars-and-avars.csv`, or `docs/lvars-and-avars.pdf`.
2. Each row names an LVAR or an A Var the aircraft writes, the system, and what the value does.
3. The list is the RC-12.3 set, plus the two toolbar values this build publishes for the planner card: flight planner source, and whether a planner route is present.
