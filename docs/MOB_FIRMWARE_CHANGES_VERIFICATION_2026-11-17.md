# Verification of the firmware change list from the EssentialSail tests (17 Nov 2026)

Checked: `ESSENTIALSAIL_MOB_FIRMWARE_CHANGES_2026-11-17.md` and `ESSENTIALSAIL_MOB_TEST_FEEDBACK_2026-11-17.md` (written by the
EssentialSail agent after the real-watch tests), against the firmware source (release 2.8.0) and the protocol document of the EssentialSail
repository at commit `f6b7fae`. Done by the watch agent on the real watch over USB, with the fake tablets of `tools/mob_test/`.
No firmware was changed by this verification.

## Result per item

| Item | Claim | Verified | How |
|---|---|---|---|
| 1 | `$MOI` gets an optional `clr` field (12 fields, `1` just before `sig`) | **Vector correct.** The line `$MOI,1,W7K2,0010,,,0,,45.12345,9.12345,1,ba4b417e*75` is reproduced exactly (HMAC-SHA256 with the key `00..1f`, first 4 bytes, XOR checksum). The current parser accepts 11 or more fields, but ignores `clr` and does not reject other values | Recomputed in Python; read `mobParseMoi()` in `mob.h` |
| 2 (W1) | Re-pairing sends only to the stored host | **True.** `pairSendRequest()` in `pair.h` uses `cfg.mobHost` whenever it is a valid address, so a second pairing (other tablet, IP changed) never uses the broadcast | Source reading |
| 3 (W2) | A pairing is lost when `CSET` (clearing `mobhost`, `mobid`, `mobkey`) and `CPAIR` are used in the same USB session | **Not reproduced.** Same sequence on the real watch against `tools/mob_test/fake_pair_tablet.py`: `mobid`, `mobhost`, `mobkey_set` were stored and survived a restart (reopening the USB port). Cause unknown: the exact commands and the USB log of the failing run are needed | `CGET` before and after, two USB sessions |
| 4 (W3) | `$MOK` up to 8 s late, `A` every 6-8 s, `/api/status` times out during an alarm | **Not reproduced** on a quiet LAN with a fake tablet: `$MOK` 14-110 ms after the `$MOI` (also with `/api/status` polled every second: 36 answers, no error, the slowest took 1.2 s), worst main-loop pass 67 ms, `A` every 5.3-5.6 s. Suspects, not proven: Wi-Fi modem sleep delaying inbound frames until the watch transmits, or the UDP-to-TCP relay. Idea to test: `WiFi.setSleep(false)` while a MOB is active | `PERF` log lines, fake tablet timestamps |
| 5 (W4) | Firmware string reports `2.7.0-s3` | **True, and explained.** The watch still runs a build made before the version number was raised. The released 2.8.0 binary does contain `2.8.0-s3`. Reflash the released binary | `CGET` field `fw`; the string search in the release file |
| 6 (W5) | Be tolerant when the tablet restarts | Reasonable. The current rule (1-4999 ahead, reset after 60 s of silence) matches the first version of the specification; the tablet counter is now persistent (spec 5b.1) | Source reading |
| 7 (W8) | Print the result of `CPAIR` on USB | Reasonable. Today only `CFG_OK` is printed at the start; the result is in `CGET` field `pair` | Source reading |
| 8 (W7) | Owner name with accents | The `N` line with `Jos%C3%A9` is reproduced exactly (vector 10). A name such as `José Ñandú` is encoded by the same function. Not yet checked on the tablet widget | `CMOBVEC` |

Answers the change list asks for:

1. **Does the siren make a sound?** No. The firmware only pulses the vibration motor (GPIO18); no audio is played. The state is `moisirenon: true`.
2. **Screen after `clr`?** Planned: leave the alarm state, show "Crew says safe" for a few seconds, then the normal MOB page in state `P`.
3. **11 or 12 fields compatible with `CMOIVEC`?** Yes: the vector will be added with the expected result (accepted, `clr` true, `siren` 0, `dist` and `brg` empty).

## Reproduce

All commands from the repository root, watch on the same Wi-Fi as the PC, the USB port free (close the watch simulator):

```
python tools/mob_test/verify_firmware.py persistence --port COM5 --code <code shown by the fake tablet>
python tools/mob_test/verify_firmware.py latency --port COM5 --watch-ip <watch IP> --host <PC IP>
```

`persistence` clears the stored pairing, pairs in the same session, reopens the USB port (restart) and compares. Start
`tools/mob_test/fake_pair_tablet.py <code> 70` first. `latency` raises an alarm for about 40 s: start `tools/mob_test/fake_tablet.py W7K2
000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f 62` first; add `--poll` to hit `/api/status` every second.
Both restore the MOB configuration of the watch at the end.

## What is planned for the next firmware (2.8.1), not done yet

1. `clr` in `$MOI`: end the alarm state, stop siren and vibration, short "Crew says safe", back to `P`, answer `$MOK`; the vector in `CMOIVEC`; any other value in that field: drop the line.
2. Re-pairing ignores the stored address unless one is typed in the same action; the stored address is only one more target.
3. After a successful pairing, read the saved id and key back and show "Paired" only if they match; print `PAIR_OK <id> <host>` or `PAIR_FAIL <reason>` on USB.
4. `$MOI` counter: resync after 2-3 valid lines in a row with increasing numbers; lower the 60 s reset.
5. Wi-Fi power saving off while a MOB is active (to be measured on the real tablet before keeping it: it costs battery).
6. A timing log of the slow parts of the main loop, to find what stalls it in the setup of the EssentialSail tests.
7. Reflash the watch with the released binary so that `fw` is right.
