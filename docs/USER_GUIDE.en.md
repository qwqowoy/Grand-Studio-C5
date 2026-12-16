# Grand Studio C5 · Developer Preview

## 1 · Install and update
Download the x64 Setup from https://github.com/qwqowoy/Grand-Studio-C5/releases and compare Get-FileHash with SHA256SUMS.txt. This preview is unsigned. If SmartScreen warns, check origin and digest before deciding whether to proceed. Keep Windows security enabled. Close the piano and DAW, choose English or Traditional Chinese, read the license, choose the application folder and select one or both formats. Allow about 3 GB free on the Windows drive, plus the downloaded installer. The desktop shortcut is optional. Start from Grand Studio in the Start menu. To update, back up your profile, close the host and run the new Setup with the same components. Windows Settings → Apps removes the program, bundled samples and shortcuts while retaining your profile.

## 2 · First sound
Open Audio in Standalone. Choose the interface manufacturer’s ASIO driver if installed, or WASAPI Shared for shared desktop audio. Exclusive mode can block other apps. Select a connected stereo output pair, 44.1 or 48 kHz and 128 samples if offered. Select the MIDI input and click Apply. Some ASIO drivers set buffer size only in ASIO Control Panel. Wait for Ready. Turn the monitor volume down before testing. Click the on-screen keys, then play your keyboard. Check the keys, pedal indicators and L/R meters. Set MIDI to all channels for diagnosis.

## 3 · Perform and Stage
Choose Original C5 for comparison. The other starting sounds are Concert, Crystal, Romantic, Studio and Pop & Jazz. Brightness adjusts tone, Hammer softness reduces highs, Recorded tails sets the captured resonance releases, Sustain limits decay length, Width moves from mono to wide, Reverb mixes the room and Master changes output level. Reduce Master if CLIP lights, then clear it. The asterisk indicates edits. Change language at the top. Stage mode shows large pads and essential controls. Esc exits. Only Standalone takes over the screen.

## 4 · Voice
Double-click a knob for its default, hold Shift for small changes, or edit the value. Ctrl+Z undoes edits and Ctrl+Y redoes them. Listen at equal levels.
- Hammer & velocity adjusts attack, fade, velocity limits, offsets, layers and dynamic contrast. Layer shift changes sample selection. This is sample processing.
- String & sustain shortens decay across registers, tunes globally and adjusts stretch. It does not extend notes beyond their recordings.
- Pedal & damper adjusts release, damping and mechanical levels. CC64 supports partial damping and recapture, CC66 holds selected notes and CC67 softens. Resonance controls recorded release layers.
- Tone balances body, midrange, treble and attack. EQ & output offers frequency, gain, Q, cuts, pan, width, output, limiter and polyphony. EQ at zero gain makes frequency and Q inaudible.
- 88 keys edits gain, pitch, brightness, velocity, attack, sustain, release level and resonance per note. Choose a row, drag the graph and compare adjacent notes before smoothing.
- Velocity curve maps input to output. Drag points, click empty space to add or remove with a right-click. Use the numeric fields for precision. Soft gives more output at equal input. Hard gives less. Save keyboard profiles separately. Zero stays Note Off.
- Reverb offers Dry, Studio, Chamber, Recital Hall, Concert Hall, Winter Hall and Cathedral. Pre-delay leaves room for the attack. Size, diffusion and early reflections shape space. Decay, damping and cuts control the tail. Width and subtle modulation spread it. Use bypass for comparison.

## 5 · Sounds and controllers
User opens Bank A–D with eight pads each. Click a filled pad to play. Empty pads select a destination. Gold fill shows the active sound. Save updates it after confirmation. Save As opens the browser. Select a slot and Save to, or use the dots or right-click for Save here, Rename, Copy, Paste, Delete, Reset working sound or Export preset. Import JSON loads an editable copy. Save it explicitly. Reset does not delete the bank. Leave the unsaved prompt on until ready for stage changes.
Standalone restores unsaved edits separately from stored pads. MIDI settings can learn a CC for the selected target. Move the controller, clear to unassign. CC64/66/67 remain pedals. Enable Program Change for programs 0–31 in bank order. Empty slots leave the sound unchanged.

## 6 · VST3 and recovery
Rescan C:\Program Files\Common Files\VST3 in a 64-bit VST3 instrument host. Insert on an instrument track, route MIDI, monitor and choose the output in the DAW. The host owns audio devices and saves each instance. Close Standalone if it holds ASIO.
- Silent or missing samples? Check Ready, Master, output routing and cables. Click C5 / ... or Samples! and locate the folder containing regions.txt, normally C:\ProgramData\Grand Studio\Grand Studio C5\Samples. Reload the plug-in or restart. Rerun Setup if files are missing. A developer environment variable GRAND_STUDIO_C5_DIR takes priority.
- Missing keyboard or ASIO? Reconnect before launch, close competing apps, install the manufacturer’s x64 driver and reinitialise. Check channel and input selection. If the plug-in is absent, keep the entire .vst3 folder together and refresh the host scan.
- High delay? Lower buffer one step. Clicks? Raise it to 256 or 512, reduce polyphony and check CPU load. Offline high-polyphony tests showed occasional deadline spikes. Hardware coverage and long sessions are still being tested. Factory voicing is in progress.
- With all instances closed, copy %APPDATA%\Grand Studio C5 for backup. User contains the 32 slots, Keyboards the curves, session-3.json the working sound and device-3.xml the hardware selection. To reset, rename the profile directory after backing it up and restart. Copy User back to restore sounds. Keep the backup until checked.
