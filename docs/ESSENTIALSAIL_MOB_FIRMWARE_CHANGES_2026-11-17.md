# EssentialWatch firmware: changes requested by the EssentialSail MOB tests

Date: 17 Nov 2026. Source: real-watch tests against the EssentialSail tablet app (details and measurements in
`ESSENTIALSAIL_MOB_TEST_FEEDBACK_2026-11-17.md`). Protocol: `Documentation/MOB_WATCH_PROTOCOL_SPEC.md` in the EssentialSail
repository (branch `feature/es-icons`, commit `f6b7fae` or later). Do the items in this order; each has an acceptance test.

## 1. Mark Safe: new `clr` field in `$MOI` (new feature, spec 5b.1 / 9.5 / 13.3)

The tablet now sends, when the crew pressed Mark Safe for this watch:

```
$MOI,1,W7K2,0010,,,0,,45.12345,9.12345,1,ba4b417e*75
```

* A `$MOI` has **11 fields without `clr`, 12 with it** (counting `MOI` and `sig`). Accept both. The signature covers everything
  from `MOI` up to the field before `sig`, so with `clr` the signed text ends in `...,9.12345,1`.
* The 11th field (before `sig`) may only be `1`. Any other value: drop the line silently.
* On a valid line with `clr=1`: end the alarm state exactly like a cancel on the wrist: stop the siren and vibration, leave the MOB screen,
  return to state `P` (normal messages). Still answer with `$MOK` for that `seq`. Do not send `A` again unless the wearer raises a new MOB.
* The tablet repeats the line (at most every 5 s) for each `A` it still receives, so a lost packet is covered.
* Update the sequence check of `$MOI` as for any other line (the `seq` belongs to the same tablet counter).
* Add the vector above to `CMOIVEC` (expected: accepted, `clr` = true, `siren` = 0, `dist`/`brg` empty).

Acceptance: raise a MOB on the watch, press Mark Safe on the tablet: within ~1 s (after item 4) the watch leaves the alarm state and sends `P`.

## 2. Re-pairing must not depend on the stored host (W1, high)

`pairSendRequest()` sends `$MOP` only to `cfg.mobHost` when it is set. After the first pairing it is always set, so pairing to another tablet
(or after an IP change) fails silently. Change it: when pairing is started from the menu or `CPAIR`, ignore the stored host unless the user typed
an address in that same action; otherwise alternate between the two broadcast addresses (and the stored host as one more target).

Acceptance: pair to tablet A, then pair to tablet B (different IP) without clearing `mobhost`: it pairs.

## 3. A successful pairing must be stored (W2, high)

Sequence `CSET {"mobhost":"","mobid":"","mobkey":""}` then `CPAIR <code>` in the same USB session: the tablet shows "Paired", but after restart the
watch has `mobhost ""`, `mobid ""`, `mobkey_set false`. Without the `CSET` it works. Look for a deferred or second `saveCfg()` with an older copy of
the config (dirty flag, local copy taken before the pairing). Fix the order, then after a successful pairing re-read the stored id/key once and
show "Paired" only if they match.

Acceptance: the sequence above, then restart: `mobid`, `mobhost` set, `mobkey_set true`.

## 4. Answer incoming UDP promptly (W3, high)

Measured: a `$MOK` for a `$MOI` leaves the watch up to 8 s late (it is sent together with the next `A`), the `A` interval is 6-8 s instead of 5.5 s,
and `/api/status` times out while the alarm is on.

* Read the UDP socket at every pass of `loop()` (or in a separate high-priority task on the core that does not draw), and send `$MOK` at once.
* Find what blocks the loop (time each part of `loop()` and print the slow ones: display refresh, Wi-Fi, web server, TLS/HTTP work).
* Targets during an alarm: `$MOI` to `$MOK` under 300 ms; `A` interval 5.5 s +/- 0.2 s; `/api/status` answers within 2 s.

Acceptance: with the tablet app (or `tools/mob_watch_test/send_mob.py`) during an alarm, log the time between `$MOI` and `$MOK` over 100 messages: 95 % under 300 ms.

## 5. Be tolerant when the tablet restarts (W5, medium)

The tablet counter is now persistent, but make the watch robust anyway: the signature is already verified, so if **2-3 valid `$MOI` arrive in a row
with increasing numbers**, even "behind" the last accepted, accept them and resync. Also lower `MOI_RESET_MS` from 60 s (a siren request must not
wait that long).

Acceptance: send `$MOI` 0001..0005 after the watch accepted 3000: the watch resyncs after the 2nd or 3rd and acts on the siren flag.

## 6. Firmware version string (W4, medium)

`CGET` / status report `2.7.0-s3`, the changelog and the MOB code are 2.8.0 (or the new number for this work). Bump the string so the tablet and the
tests can tell builds apart.

## 7. USB feedback for `CPAIR` (W8, low)

Print `PAIR_OK <id> <host>` or `PAIR_FAIL <reason>` on USB when the pairing ends (today only `CFG_OK` at the start).

## 8. Owner name (W7, low)

Set `mobowner` to a name with accents and a space (for example `José Ñandú`) and check that the tablet MOB widget and banner show it
(the `N` message is `%XX`-encoded UTF-8, spec 3.5). Report the result in the next feedback file.

## 9. Questions to answer in your reply

1. Does the siren make real sound at full power, or only the motor pulse? (The status shows `moisirenon: true`; nobody heard it in the tests.)
2. After item 1, what is the watch screen after `clr`: back to the normal screen, or a "Crew says safe" message for a few seconds? (A short message is welcome, but the state must be `P`.)
3. Is the 11-or-12-field parser change compatible with your `CMOIVEC` layout?

## Test tools

`tools/mob_watch_test/` in the EssentialSail repository: `send_mob.py` (`--pair CODE`, `--name`, scenarios, answers `$MOI` with `$MOK`),
`relay_udp_tcp.py` (real watch to the app on an emulator), `watch_status.py` (polls `/api/status`).
