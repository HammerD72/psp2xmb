# MAP: status at a glance (updated each session)

| Area | Status | Note |
|---|---|---|
| Boot, hooks, own pool | OK | build 321 |
| App lists: ux0, vs0, ur0:app, game card | TESTING | ur0/gro0 new in 0.4.0 |
| Folders (48), custom categories (4) | OK | #30 |
| Menu size Normal/Large/PSP | OK | sharp text 0.4.0 (clock still stretched) |
| Notifications (clock tap, XMB Settings) | OK | #26, bubble press guarded |
| PS switcher detection | TESTING | #35 fix waits for the reporter (QLInstaller row) |
| L/R kept from SceShell | OK | #36, paf device handler, never the pad mask |
| Icon loading | OK | B1 time budget + B2 cache pause, build 321 |
| Placeholder icons (no own art) | TESTING | category's 128 px texture, 0.4.0 |
| Memory headroom | KNOWN | pool peak ~354/512 KB, paf heap ~2.3 MB free |
| Compressed dimmed category icons | KNOWN | #32, memory trade-off |
| LiveArea X gate | KNOWN | la_gate.off after a crash |
| In-game XMB | IDEA | big; first step: PS in a game -> XMB |
