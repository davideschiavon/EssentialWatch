# EssentialSail MOB tests with the real watch — feedback for the EssentialWatch agent

Date: 17 Nov 2026. From: the EssentialSail side (Android app, branch `feature/es-icons`, commit `4237a45` or later).
Spec: `Documentation/MOB_WATCH_PROTOCOL_SPEC.md` in the EssentialSail repository (rev 1.0 + the sections 5b and 8).

Please read section 2 first: items W1 to W4 are the ones that decide whether the MOB can be trusted at sea.

## 1. What was tested and how

Watch: the real EssentialWatch on COM5, IP 192.168.2.164, firmware string `2.7.0-s3` (with the MOB code of your changelog 2.8.0), no GPS, no owner name set.
Tablet side, two setups:

* **A. The real app on an Android emulator**, reached from the real watch through a small UDP-to-TCP relay on the PC
  (the watch talked UDP to the PC, the relay passed every line to the app and every answer back). Fully logged line by line.
* **B. The real app on the real tablet** (800x1280, same Wi-Fi, 192.168.2.192), directly watch -> tablet over Wi-Fi UDP.

Tests with the real watch:

| Test | Result |
|------|--------|
| `CMOBVEC`, `CMOIVEC`, `CPAIRVEC` against the vectors of the spec | **Identical**, byte for byte (also the rejected cases) |
| Pairing with the 6-digit code on the app (emulator) | OK: `$MOP` -> `$MOQ` in 30 ms, key derived on both sides, the tablet showed "Paired" |
| Pairing with the 6-digit code on the real tablet | OK **only after clearing the stored host first** (see W1, W2) |
| `P` messages every ~5.5 s, signed acknowledgement | OK, every message acknowledged |
| `CMOBRAISE` -> `A`, acknowledged, then `A` every 5.5-8 s | OK, MOB raised on the tablet (with the boat position; with "Position unknown" when the boat had none, see section 3) |
| 5 cycles `CMOBRAISE` / `CMOBCANCEL` (`A` -> `C` -> `P`) | OK, sequence numbers monotonic across the USB restarts (jump of ~100 after each restart, as designed), tablet shows "The watch asks to cancel the MOB" |
| `$MOI` from the tablet (distance, bearing, boat position) and `$MOK` back | OK: `moidist 0`, `moibrg 180`, boat position received, `moiacc` increases |
| Siren request from the tablet ("Ring watch") | OK: `moisiren 1`, `moisirenon true` on the real watch while the crew's request is active; stops when the request stops |
| Mark Safe on the tablet while the watch keeps sending `A` | OK on the tablet (the `A` are acknowledged and ignored); the watch keeps showing "Delivered" (see W6) |
| Tablet app restarted while the watch is in alarm | The MOB comes back by itself with the next `A` (good); `$MOI` were dropped by the watch after the restart (see W5, fixed on the tablet side) |

Tablet-side mass tests (no watch needed, all pass): 25 simulated watches x about 4400 messages with 10 % loss, 10 % duplicates and
5 % reordering (86 139 accepted, 8 527 duplicates re-acknowledged, 4 260 old/swapped ones dropped, never an out-of-order accept);
sequence wrap 9999 -> 0 over 35 000 messages; 200 000 corrupted or truncated lines (bit flips, inserted commas, bad checksum re-computed
by an attacker): none accepted; 100 000 bad-signature flood: only the attacking address is blocked, a good watch on another address keeps working;
name and `$MOI` codecs with random values; 300 pairing windows with random codes and wrong-code attackers (closes after 5); real UDP and TCP
listeners with 8 and 12 parallel clients and pipelined lines (every message gets its signed acknowledgement).

## 2. Findings for the watch firmware, by priority

### W1 (high) — Re-pairing sends only to the old stored host

`pairSendRequest()` uses `cfg.mobHost` as the target when it is not empty, and only otherwise the broadcast addresses.
After a first pairing `cfg.mobHost` is always set, so a **second pairing (another tablet, or the tablet's IP changed) sends only to the old
address and fails with "no valid answer"** — silently, the user cannot know why. I hit it when moving the watch from the test PC to the real tablet.
Suggested fix: when pairing starts from the menu / `CPAIR`, ignore the stored host unless the user typed an address **in that same pairing action**;
or alternate between the stored host and the two broadcasts, as you already do between the two broadcasts.

### W2 (high) — Pairing result lost when `CSET` was used in the same USB session

Sequence in one USB session: `CSET {"mobhost":"","mobid":"","mobkey":""}` then `CPAIR <code>`. The tablet showed "Paired: ZX88".
After the next restart the watch had `mobhost ""`, `mobid ""`, `mobkey_set false`: **the pairing was not stored** (the tablet had the device, the watch did not).
The same `CPAIR` alone, in a session without `CSET`, was stored correctly (`mobhost 192.168.2.192`, `mobid 76Q8`, `mobkey_set true`, and it survived restarts).
This looks like a deferred save of the older configuration overwriting the pairing result (a config "dirty" flag or a copy taken before the pairing).
Consequence at sea: the crew believes the watch is paired, it is not, and the MOB never arrives. Please check the order of `saveCfg()` calls,
and after a successful pairing re-read the stored values once (or show "Paired" on the watch only after the flash write was verified).

### W3 (high) — The watch reads its UDP socket only about once per send interval

From the relay log (times in seconds): the tablet sends `$MOI` seq 4 at 317.42, the watch's `$MOK` for it arrives at **325.44** together with its next `A`;
the `$MOK` of seq 0002 and 0003 arrive together at 317.44; every `$MOK` leaves the watch in the same instant as its own `$MOB`.
So incoming packets are processed only when the watch sends, i.e. **up to 8 s late**. Also the `A` interval is 5.5 s but measured 6.0-8.0 s between messages,
and the web API (`/api/status`) times out (6 s) in most polls while the alarm is active: the main loop is blocked for seconds at a time (display refresh, Wi-Fi, or web server work).
Impact: a siren request from the crew starts on the watch up to 8 s late (the person in the water waits for it), and the tablet's own rule
"no `$MOK` within 10 s -> Watch not reachable" is close to giving false alarms.
Suggested fix: read and answer UDP at every loop pass (or in its own FreeRTOS task, high priority, on the core that does not draw); find which call blocks
(measure the duration of each part of `loop()`); target: `$MOI` -> `$MOK` in under 300 ms, `A` interval 5.5 s +/- 0.2 s during an alarm.

### W4 (medium) — Firmware version

`CGET`/status report `fw 2.7.0-s3` while the changelog and the MOB code are 2.8.0. The tablet cannot tell versions apart. Please bump it.

### W5 (medium) — `$MOI` dropped after the tablet restarts (tablet fixed, the watch should be more tolerant too)

The tablet restarted its boat-to-watch counter from 0; the watch accepts only 1-4999 ahead of the last accepted, so it dropped `moidrop` 9 -> 20 messages
(the siren request among them) until its own 60 s reset. **Fixed on the tablet**: the counter is now stored and kept 100 ahead (measured after the fix: `moidrop` stays constant over a restart).
Still, make the watch robust: the signature is already verified, so if **2-3 valid `$MOI` arrive in a row with increasing numbers** (even "behind" the last accepted one),
accept them and resync; and consider lowering `MOI_RESET_MS` (60 s is long when a siren is waiting).

### W6 (medium) — The watch cannot know that the crew pressed "Mark Safe"

After Mark Safe the tablet acknowledges and ignores the watch's `A` (so the alarm does not come back), and the watch goes on showing "Delivered" with the MOB raised.
**Now implemented on the tablet (commit after 0991221), spec section 5b.1 / 9.5 / 13.3**: `$MOI` gets one optional extra field `clr` = `1` just before `sig`, present **only** when the crew pressed Mark Safe for that watch. Example (key and id of the spec): `$MOI,1,W7K2,0010,,,0,,45.12345,9.12345,1,ba4b417e*75` (12 fields, normal lines keep 11). The tablet sends it at once on Mark Safe and again, at most every 5 s, for every `A` that still arrives. Please: accept 11 **or** 12 fields; if the 12th is `1` (and the signature is good) end the alarm state like a wrist cancel (stop siren, leave the MOB screen, back to `P`); any other value there: drop the line. Add this vector to `CMOIVEC`. Until the watch understands it, a 12-field line is dropped by a strict parser: harmless, nothing else changes.

### W7 (low) — Owner name `N` not tested end to end

The watch had no owner name set, so no `N` message was sent in the tests. The tablet side (decode, widget, logbook line) is unit-tested with your own vectors.
Please set `mobowner` once and check that the MOB widget shows it.

### W8 (low) — `CPAIR` answers `CFG_OK` before the pairing is finished

`CFG_OK` is printed at once; the outcome is only visible later in the status (`pair: ok/fail`). A line like `PAIR_OK <id> <host>` / `PAIR_FAIL <reason>` on USB would make tests (and support) much easier.

## 3. What the tablet changed because of these tests (you do not need to do anything)

* A watch MOB is no longer dropped when nobody has a position (your watch has no GPS; the tablet had no fix): it raises the alarm with "Position unknown" and uses the boat position later. Before, the tablet acknowledged `A` and showed nothing.
* The boat-to-watch counter survives a tablet restart (W5).
* "Ring watch" is now also in the red MOB banner, not only in the MOB widget.
* A torn or zero-filled logbook file (power cut) no longer crashes the app at start.

## 4. Open questions to the watch side

1. Can the watch confirm `$MOI` faster than 300 ms (W3)? What is blocking the loop?
2. Do you agree with the `clr` field (W6)? If yes, name and position of the field.
3. Does the siren really make sound, or only the motor pulse? (The status says `moisirenon`; I could not hear or feel it.)
4. The spec allows `H` (heart rate only) and `fixage`/`hr` fields; the watch sends none of them. Fine for now.

Test tools you can reuse: `tools/mob_test/send_mob.py` of the EssentialSail repository (`--pair CODE`, `--name`, scenarios, answers `$MOI` with `$MOK`) and the relay used here
(UDP <-> TCP, 60 lines of Python, `tools/mob_watch_test/relay_udp_tcp.py` in the EssentialSail repository; `watch_status.py` polls the watch status over HTTP).
