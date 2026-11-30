# DeskFlow Controller Rev 2.1 — Engineering Design Notes

1. **1S2P Strict Compliance (`04_SUPERCAP_BACKUP.kicad_sch`):**
   - Never connect `3.0 V` supercapacitors directly to `5 V` or across a `2S` topology without verified active balancing. Rev 2.1 enforces **`SC1 // SC2` (`1S2P = 6.6 F`)** charged from `XC6206P332MR` (`3.30 V`) -> `1N4148WS` -> `66 Ω` (`<= 2.88 V` across `25–70°C`), then boosted to `+3V3_SCAP` (`3.39 V`) via `TPS61023DRLR` into `TPS2116DRLR`.
2. **Single-Buck Backed-Up Default (`05_BUCK_3V3_RAILS.kicad_sch`):**
   - `JP_SINGLE_BUCK` defaults to `1-2` (`+3V3_MCU -> +3V3_PERIPH`), leaving `MOD_BUCK2` unpopulated. This keeps the MCU, TFT, and `3.3 V` MicroSD on one common backed-up `3.3 V` rail — eliminating `3.3 V` SPI ESD clamp backfeed and letting firmware flush/unmount MicroSD safely during power fail.
3. **TPS2116 `MODE` & `PR1` Verification:**
   - Tying `MODE` to `+5V_IP5306` enables Priority Mode during normal `5.0–5.15 V` operation (`PR1 = 1.24 V`) and smoothly falls into Auto-Switch (`VIN2 > VIN1`) when `+5V_IP5306` reaches `0 V` (`PR1 = 0 V << 0.35 V`), completely avoiding the `(MODE=0, PR1=1)` High-Z shutdown state.
4. **USB-C `D_TVS` (`SMAJ6.0A`) Transient Residual Note:**
   - `SMAJ6.0A` clamps fast `10/1000 µs` surge pulses to `10.3 V`, while `IP5306 VIN` datasheet states `5.5 V` continuous max (`12 V` transient claim). Keep `C1`/`C2` (`10 µF`) right at `J_USB` / `MOD_IP5306 VIN` and use only compliant `5 V` USB-C power adapters.
5. **USB-C `J_USB` (`TYPE-C-31-M-12`) & `GPIO17` Buzzer Notes:**
   - Verify `TYPE-C-31-M-12` oval shell slots (`4×`) + NPTH alignment pegs (`2×`) in PCB footprint before fab.
   - `J_BUZZER` is Active-LOW on `+3V3_MCU` with `R_BUZ_PU = 10 kΩ` so `GPIO17` stays silent `HIGH` during boot and resets cleanly with zero `5 V -> 3.3 V` PNP backfeed.
6. **Physical Measurement Gate (`MOD_*` Footprints):**
   - **ALL** breakout boards (`MOD_IP5306`, `MOD_BUCK1`, `MOD_AUDIO`, `MOD_SD`, `3× MOD_TTP`) use provisional footprints and **MUST NOT** go to PCB layout until the actual purchased modules are measured with calipers.
