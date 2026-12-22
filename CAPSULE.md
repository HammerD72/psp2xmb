# CAPSULE (handoff for Claude; overwrite each session, <= 35 lines)

## 2026-12-22: v0.4.1 released (tag on 5956347); test/vita-wallpaper is ahead of main, untested on hardware
On the test branch since v0.4.1:
- #38 (LED, PCH-1000 + noled): ur0:data/psp2xmb/pad_filter.off keeps the L/R filter out, for an A/B test.
- #39 part 1: Kept (s_keep_folder/order/played) holds the lines of missing apps and writes them back.
  ROMs not kept. s_order_have = 0 after a scan in another Sort (Manual saved an empty order before).
- #39 part 2: XMB Settings > Categories > rows 30/31, layout_backup / layout_restore, ur0:data/psp2xmb/backup/.
  Restore waits in frame() for the icon pass (s_restore + s_cache_stop), then rescans with s_skip_save.
  Whether a database rebuild really hits part 1's bug is unproven: no log from the reporter.

## Next
1. User tests the CI build: remove a game card / back up, change folders, restore.
2. #38: comment asking for the A/B test is drafted, needs the user's OK to post.
3. Waiting for the user's OK (input ownership): D-pad after Triangle > Delete slides SceShell's strip to a
   suspended app's LiveArea. Theory: set_focus_tree is edge-triggered, SceShell rebuilds home after a delete.
4. Ideas not built: PS in a game -> XMB, B3 raw-pixel icon cache, sharp clock, in-game XMB, Homebrew category.

## Rules that bit this session
- Quiet log hides "home visible"/"layout:" lines and caps others: missing lines are not missing events.
- Never touch paf's pad mask (SceShell owns it). Docker = Rancher Desktop, slow to come up.
