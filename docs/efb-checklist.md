# EFB Checklist app

The tablet Checklist app runs a normal checklist the crew can tick off, section by section. The built-in list is the Fly UK DASH-8-Q400 normal checklist. Carriers can add their own lists as files.

This checklist is for home flight simulation only. It is not for real-world flying.

## Fly UK credit

Provider name: **Fly UK**

Source: [Fly UK DASH-8-Q400 checklist V1](https://flyuk.aero/assets/downloads/resources/checklists/UKV-PRD-DASH8%20Q400-CHECKLIST-V1.pdf)

The Checklist app shows that name and that URL while the Fly UK list is in use. The same credit is on Settings > About.

## Choosing a provider

Settings > Accounts > Checklist provider picks the list. The Checklist app has the same choice.

The choice is saved for the livery loaded now. Another livery can use another provider. The saved map is `chk_prov` in `dh8d_efb.cfg`, as `livery=provider` pairs separated by `;`. The livery key is the same plain livery name the cabin light uses.

Flight Planner and Charts source on the same Accounts page are saved the same way, as `fp_liv` and `charts_liv`. An older file that only has the global `fp_src` still loads: that value is used until the livery has its own `fp_liv` entry.

If the saved provider file is missing, the tablet uses Fly UK until that file is back or another provider is chosen.

## Import folder

Put checklist files in the simulator work folder of this aircraft:

| Simulator | Folder |
|---|---|
| MSFS 2024 | `%APPDATA%\Microsoft Flight Simulator 2024\WASM\MSFS2024\dh8d-fs\work\checklists` |
| MSFS 2020 | `%APPDATA%\Microsoft Flight Simulator\Packages\dh8d-fs\work\checklists` |

Create the `checklists` folder if it is not there. Then tap **Reload files** in the Checklist app, or load the aircraft again.

The tablet reads:

- every name listed in `index.txt`, one file name per line
- if `index.txt` is missing: `flyuk.json`, `flyuk.csv`, `checklist.json`, `checklist.csv`, and `01.json` / `01.csv` through `16.json` / `16.csv`

A file whose `provider` is `Fly UK` replaces the built-in Fly UK list. Any other provider name is added to the provider list.

Keep each file under 64 KB. Use letters, digits, spaces, `.`, `_` and `-` in file names.

## JSON format

UTF-8. One checklist per file.

```json
{
  "provider": "Example Carrier",
  "title": "DASH 8 Q400 NORMAL CHECKLIST",
  "credit": "Example Carrier",
  "source": "https://example.invalid/checklist.pdf",
  "sections": [
    {
      "name": "PRE START",
      "items": [
        {"challenge": "PARKING BRAKE", "response": "SET"},
        {"note": "Request clearance"},
        {"ref": "PFD = Primary Flight Display"}
      ]
    }
  ]
}
```

| Field | Meaning |
|---|---|
| `provider` | Name shown in Settings and in the app. Required. |
| `title` | Checklist title. Optional. |
| `credit` | Who wrote the list. Optional. Defaults to `provider`. |
| `source` | URL or short source note. Optional. |
| `sections` | Ordered list of sections. Required. |
| `name` | Section title. |
| `challenge` | Left-hand item. `response` may be empty for a flow step. |
| `note` | A call or gate in the flow. The crew can tick it. |
| `ref` | A read-only line, such as an abbreviation. |

`docs/checklists/flyuk-q400.json` is the Fly UK list in this format.

## CSV format

UTF-8. One checklist per file. Commas inside a value need double quotes.

```csv
provider,Example Carrier
title,DASH 8 Q400 NORMAL CHECKLIST
credit,Example Carrier
source,
section,PRE START
item,PARKING BRAKE,SET
item,DOORS,CLOSED
note,Request clearance
ref,PFD = Primary Flight Display
section,AFTER LANDING
item,FLAPS,RETRACTED
```

| Row | Meaning |
|---|---|
| `provider,name` | Provider name. Required, before the first section. |
| `title,text` | Optional title. |
| `credit,text` | Optional credit. |
| `source,text` | Optional source. |
| `section,name` | Starts a section. |
| `item,challenge,response` | A checklist item. Response may be empty. |
| `note,text` | A flow call the crew can tick. |
| `ref,text` | A read-only line. |

A sample file is `docs/checklists/example-carrier.csv`.
