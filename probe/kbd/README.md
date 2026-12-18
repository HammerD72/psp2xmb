# kbdprobe: can psp2xmb read a Bluetooth keyboard?

A test plugin. It changes nothing on screen and hooks nothing: it only writes
what it sees from the keyboard and the buttons to `ux0:data/kbdprobe.log`.

## Install
1. Pair the keyboard: Settings > Devices > Bluetooth Devices.
2. Copy `kbdprobe.suprx` to `ur0:tai/`.
3. In `ur0:tai/config.txt`, add under `*main` (keep psp2xmb's line as it is):
   ```
   ur0:tai/kbdprobe.suprx
   ```
4. Reboot. If anything goes wrong at boot, hold L while booting to skip plugins.

## Test (wait about 30 s after the home screen appears)
1. On the XMB, press each slowly, one at a time: Up, Down, Left, Right, Enter,
   Esc, Backspace, Space, Tab, a, z, then Shift+a.
2. Hold Right for 2 seconds.
3. Turn the keyboard off, wait 5 s, turn it back on, press Enter.
4. Open the browser (or any text field) and type a few letters: does typing still work?
5. Press Up and Down on the D-pad once each.
6. Send `ux0:data/kbdprobe.log`.

If the log shows `keyboard found` but no `peek:` line with keys, create an
empty file `ux0:data/kbdprobe.read`, reboot and repeat steps 1-6.

## Remove
Delete the line from `config.txt` and `ur0:tai/kbdprobe.suprx`, then reboot.
