# v0.3.0-beta

- Port to Geode 6.1.0, Android only
- Record and correct the player position on every physics step instead of once per frame
- Fix player 2 physics being recorded against player 1 data
- Fix playback stalling forever after a checkpoint respawn or a skipped frame
- Restore held buttons correctly after a practice mode respawn
- Track every button separately so platformer left and right inputs are not dropped
- Fix an out of bounds read at the end of the physics data during playback
- Fix the TPS setting being reset to 240 every frame
- Fix the hitbox thickness setting never being saved
- Fix layout mode colors using the green channel for blue
- Fix the foreign macro warning never showing
- Foreign macros keep every input made on the same frame
- Fix SLC macros always being reported as unsupported
- Practice fix no longer restores sprites, particles and other visual pointers
- Handle both players' rotation after a checkpoint load
- Cache settings so hitbox drawing and the TPS loop stay fast on phones
- Safer macro loading with truncated or damaged files
- Show macro load and save results in the menu
- Remove the Windows only recorder and desktop code


# v0.2.0-beta

- Make the bot a lot more accurate
- Change main keybind to &lt;Right Shift&gt;
- Add keybind switcher
- Add TPS bypass
- Add foreign macro support (only .re3 and .slc for now)
- Add frame stepper
- Improve practice fix a lot
- Make accuracy fix a separate toggleable option
- Fix layout mode (it was broken apparently lol)
- Fix a lot of small bugs, mod incompatibilities and crashes

# v0.1.3-beta

- Add trajectory tracer

# v0.1.2-beta

- Decouple video and audio recorders
- Add a merge section to recorder
- Add a raw FFmpeg section to recorder
- Add Copy Hack
- Fix render sometimes starting before level enter delay goes out

# v0.1.1-beta

- Replace a few functions to the geode builtins to be compliant with index
  guidelines
- Add a button to just render the audio

# v0.1.0-beta

- Take internal recorder out of alpha, it is now stable
- Add fade out to internal recorder
- Add hacks state saving
- Add customizable hitboxes colors
- Change some GUI aspects to be more visually pleasant

# v0.0.2-alpha

- Replace audio recorder
- Fix quite a few bugs and crashes
- Remove warning before recorder

# v0.0.1-alpha

Initial release.
