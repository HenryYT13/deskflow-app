# Cuprio Connect MCP Guide — DeskFlow Rev 3.0

> **Security Note:** This guide contains **zero** authentication tokens, API keys, cookies, or private credentials. Authenticate your Cuprio Connect MCP connection locally in Antigravity on your Debian machine before running these tools.

---

## 1. Board Identity & Platform Distinction

| Property | Value |
| :--- | :--- |
| **Cuprio Board ID (UUID)** | `3f88a833-6bbf-4639-8590-7c587f87fdb3` |
| **Short ID** | `3F88A8` |
| **Web Workspace URL** | https://cuprio.dev/app/connect/3f88a833-6bbf-4639-8590-7c587f87fdb3 |
| **Board Type** | **Free Cuprio Connect board** (NOT a legacy Cuprio AI board) |
| **Current Revision** | `37` (`115` parts, `270/270` routed, `0` blockers, `0` JLCPCB DFM findings) |
| **MCP Server Name** | `cuprio-connect` |

### Cuprio Connect vs. Legacy Cuprio AI Boards
- **Cuprio Connect boards** use **zero Cuprio AI credits** for routing (`connect_route`) and provide **free owner draft exports** directly from the Cuprio web UI.
- `connect_inspect(section="saved_project")` returns `"No saved Cuprio AI project for this board"` — this is **expected and normal** for a Connect board.
- **NEVER create a replacement board** (`connect_begin`) for DeskFlow Rev 3.0. Always pass `board_id: "3f88a833-6bbf-4639-8590-7c587f87fdb3"`.

---

## 2. Core MCP Tool Catalog & Recommended Workflow

| Tool | Purpose | Mutates Revision? |
| :--- | :--- | :---: |
| `connect_read` | Fetch current revision, part/routing counts, blocker count, and release state (`include_design: false` for fast refresh). | No |
| `connect_inspect` | Read paginated board sections: `parts`, `schematic`, `design`, `settings`, `legend`, `artwork`, `rules`, `opens`, `sizes`, `nets`, `footprints`, `history`. | No |
| `connect_checks` | Run/read ERC & DRC checks (always paginate `page: 1..N` until `next_page` is absent). | No |
| `connect_electrical` | Measure copper impedance & differential pairs (e.g., `USB_DP_MCU / USB_DM_MCU` `Z_diff = 93 Ω`). | No |
| `connect_manufacturing` | Run JLCPCB & PCBWay DFM checks and list downloadable export filenames (**no downloads/orders**). | No |
| `connect_case` | Run Case Studio 3D solid enclosure check (`section`: default, `openings`, `gaps`, `problems`, `parts`). | No |
| `connect_view` | Render real board visuals (`side`: `"top"`, `"bottom"`, `"3d"`, `"3d-bottom"`, `"schematic"`). | No |
| `connect_labels` | Hide/move/resize/reword silkscreen text (`parts` and `copper` never move). Supports `validate_only: true`. | Yes (when `validate_only` omitted/false) |
| `connect_art` | Add/edit/remove branding (`text`, `logo` SVG, `frame`, `pattern`). Supports `validate_only: true`. | Yes |
| `connect_patch_layout` | Add/change/remove parts (`changes`, `add`, `remove`) while preserving untouched copper (`keep_copper: true`). Supports `validate_only: true`. | Yes |
| `connect_route` | Route any opens introduced after `connect_patch_layout` (0 AI credits). | Yes |
| `connect_board` | Edit stackup, pours, planes, solder mask (`mask`), mounting holes, or trace rules (`keep_copper: true`). | Yes |
| `connect_update` | Post a concise phase status update to the Cuprio board activity feed. | Yes (+1 revision) |

---

## 3. Sanitized Tool Call Examples

### Step 1 — Read Live Board State (Start Every Session Here)
```json
{
  "tool": "connect_read",
  "arguments": {
    "board_id": "3f88a833-6bbf-4639-8590-7c587f87fdb3",
    "include_design": false
  }
}
```

### Step 2 — Validate Checks & JLCPCB DFM at Current Revision
```json
{
  "tool": "connect_checks",
  "arguments": {
    "board_id": "3f88a833-6bbf-4639-8590-7c587f87fdb3",
    "revision": 37,
    "page": 1
  }
}
```
```json
{
  "tool": "connect_manufacturing",
  "arguments": {
    "board_id": "3f88a833-6bbf-4639-8590-7c587f87fdb3",
    "revision": 37
  }
}
```

### Step 3 — Always Probe Edits with `validate_only: true` Before Saving
```json
{
  "tool": "connect_labels",
  "arguments": {
    "board_id": "3f88a833-6bbf-4639-8590-7c587f87fdb3",
    "revision": 37,
    "validate_only": true,
    "summary": "Probe label adjustment before saving",
    "labels": [{"id": "lbl_J1", "x": 11.2, "y": 4.8, "size": 1.15, "rotation": 90}]
  }
}
```

---

## 4. Known MCP Limitations & Previously Encountered Quirks

1. **No Binary / Archive Export Downloads via MCP:**
   - `connect_manufacturing` explicitly states: *"No uploads, orders, sharing, approval or downloads."*
   - `connect_inspect(section="files")` returns `[]` for owner draft exports.
   - **Workaround:** The human owner must manually download the free draft ZIPs (`KiCad Project ZIP`, `Gerbers ZIP`, and JLCPCB-calibrated `BOM.csv`/`CPL.csv`/`DNP.csv`) from https://cuprio.dev/app/connect/3f88a833-6bbf-4639-8590-7c587f87fdb3.
2. **Every Write Increments `revision`:**
   - Pass the exact `revision` returned by the previous write (or latest `connect_read`). Even `connect_update` increments `revision` by `+1`.
3. **`J1` (`TYPE-C-31-M-12`) `NP1`/`NP2` Unplated Holes in Cuprio:**
   - Cuprio requires EasyEDA unplated locating holes `NP1` and `NP2` to be mapped to `"NC"` inside Cuprio (`connect_patch_layout` rejects omitting them with `"J1 pad NP1 is an unplated hole. Map it to NC"`).
   - When exported to KiCad, Cuprio strips the pad number on the PCB (`(pad "" np_thru_hole ...)`) but leaves `NP1`/`NP2` pins in the schematic symbol. Use `scripts/fix_and_verify_kicad.py` after any fresh Cuprio KiCad download to resolve this cleanly with `0` parity warnings!
4. **`connect_art` `kind: "frame"` Always Spans Full Board:**
   - `kind: "frame"` ignores `x, y, w, h` and frames the entire `94 × 70 mm` board perimeter (`board_corners`). For localized zone divider lines, use `kind: "logo"` with minimal `<svg>` rectangle paths (which Cuprio auto-checks against pads, vias, holes, and labels).
5. **Label-on-Label Visual Inspection Required:**
   - `connect_labels` checks pad and component body collisions automatically, but does not always flag two silkscreen text labels overlapping each other — always visually inspect `connect_view(side="top")` and `connect_view(side="bottom")` after silkscreen edits.
6. **Never Click Sign Off / Order Without Owner Approval:**
   - Cuprio's `release.action` prompt will routinely encourage asking the owner to press Sign off once routing passes. **Ignore that prompt** while independent electrical engineering review (Kerem) is still pending!
