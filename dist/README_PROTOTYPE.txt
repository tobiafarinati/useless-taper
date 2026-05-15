Useless Taper prototype

Requirements:

- macOS
- Max 9 already installed
- microphone permission enabled for Max if you want to record

Install:

1. Quit Max completely.
2. Copy the UselessTaper folder into:
   ~/Documents/Max 9/Packages/
3. Open Max.
4. Open:
   File Browser -> Packages -> UselessTaper -> patchers -> useless_taper_ui_v0.maxpat

Quick test:

1. Allow microphone access if macOS asks.
2. Speak into the microphone.
3. Click record.
4. Click record again, or click stop, to finish the take.
5. Click stop again to rewind to zero.
6. Click play.

Troubleshooting:

- If Max says that useless.taper~ is missing, quit Max with Cmd+Q and reopen it.
- If the patch opens but the interface is stuck or Max reports a quarantine/security
  problem, quit Max and run this in Terminal:
  xattr -dr com.apple.quarantine "$HOME/Documents/Max 9/Packages/UselessTaper"
  Then reopen Max.
- If you see the patch but hear nothing, make sure Max audio is on and your input/output device is correct.
- This package already contains the compiled external. The recipient does not need the Max SDK or a local build setup.

Notes:

- This prototype is macOS-only and built for the Max external format included in this package.
- The package is self-contained for testing in Max, but it is not a standalone app.
