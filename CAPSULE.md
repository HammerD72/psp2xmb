# CAPSULE (handoff for Claude; overwrite each session, <= 35 lines)

## 2026-12-21: v0.4.0 prepared on test/vita-wallpaper (6ef2233), not released
Released: v0.3.4 (main 1db968f, tag v0.3.4). PSVitaAlive PR #228 (unmerged) points at v0.3.4.
Since v0.3.4, on the test branch (hw-tested up to 3839780, build 321; the last 4 commits untested):
- Sharp text at Large/PSP (ad3fc96, cc5ef63): text_sharp() sets TextStyleAttribute_Point x menu size,
  box grown, SetScale 1/f; 0.5 pt tolerance, gives up if a set doesn't stick. Clock/battery still stretched.
  Test 318 froze at 125% before cc5ef63 (point reset every frame); 319/320 fine (avg 0.24-0.55 ms layout).
- Apps from ur0:app and gro0:app (0b38d1b): App.dev 0/1/2, k_app_dirs, no Delete for card games;
  apps.bin key covers both, AXP3; rescan_if_installed also checks ur0 count + card title ID (1189062).
- #35 switcher (e415752): dropped store row trusted again once SceShell hides it; 2 s grace with Shown.
- #36 L1/R1 (6435779): paf pad DEVICE HANDLER filter (pad_filter), never SetMask: SceShell saves and
  restores the pad mask itself (test 318: 0xC00 kept, 0x800 of its own). Self-check removes the filter if
  readings arrive empty. Input-ownership change OK'd by the user for this.
- Icons: B1 (939ad2b) decode by time, 3 ms a frame, max 4 still / 3 moving; B2 (3839780) bg_wait()
  holds the cache thread within 0.5 s of input (max 3 s). User: "way snappier" (build 321).
- Rows without their own icon show s_cat[s_selected]'s texture (its 128 px gxt once loaded), s_cat_hd_gen.
- Log cleanup (774ab01, 562ca96); frame time is Debug-log only.

## Next
1. User tests the 0.4.0 CI build. Then, with OK: merge test -> main (--no-ff), tag v0.4.0, release
   (only the suprx changed; rco + data zip as v0.3.4), PSVitaAlive PR #228 -> v0.4.0, issue comments
   (#34, #36; #35 waits for the reporter) shown to the user first.
2. Ideas not built: PS in a game -> XMB instead of the game's LiveArea (strip_to_home), B3 raw-pixel
   icon cache, sharp clock, in-game XMB (big; impose layer).

## Rules that bit this session
- Quiet log hides "home visible"/"layout:" lines and caps others: missing lines are not missing events.
- Never touch paf's pad mask (SceShell owns it). Docker = Rancher Desktop, slow to come up.
