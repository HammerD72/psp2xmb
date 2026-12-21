# NOW (for you; overwritten each session)

**Date:** 2026-12-21. psp2xmb **0.4.0** is ready on the test branch, not released yet.
Install the CI build's `psp2xmb.suprx` (the rco and icons are the same as v0.3.4).

New since v0.3.4:
- Apps installed to `ur0:app` (VitaDeploy) and the game card are listed; the list updates when you come home.
- Sharp text at Large / PSP Menu size.
- L / R no longer flip SceShell's pages behind the XMB (#36).
- XMB over the PS switcher with QLInstaller's row: fixed (#35, waiting on the reporter).
- Icons load faster, and background icon work waits while you press buttons.
- Apps and ROMs without an icon show their category's icon, sharp.

**Please check:** a ROM without art at PSP size, scrolling a long list, R1 with an app running,
then send the log. After that: merge, tag and release v0.4.0 on your OK.
