# CueStack for Unreal Engine 5.9

Double-click **Play Demo.cmd** for the house camera and looping show. Space advances, Backspace goes back, B blacks out, A resumes automatic playback, and L toggles local Art-Net monitoring. Click inside the window for keyboard focus.

Open **Review.html** directly in Chrome to step through rendered stills. Notes are stored locally per revision. Export the JSON before moving the page, clearing browser data, or sending notes back. Each revision is identified by a digest of the rendered images and cue descriptions. There is no cloud account or shared server.

## Editor workflow

1. Run **Open Editor.cmd** and choose Tools → Cue Stack. Enable Realtime in the viewport. Use the House camera or Play for the audience view.
2. Select a cue to fade to it. Select a fixture row to edit its channels in Details. The demo uses universe 1, addresses 1–264, in blocks of 11. The panel loads the first cue list in the asset registry. The game loads /Game/Shows/LS_Demo.
3. For a software console, run `python Scripts/console.py` in this folder. It sends ArtDMX at roughly 25 Hz to 127.0.0.1 port 6454, external universe 1. Add `--cue 3` to hold one look. Stop with Ctrl+C. In the panel click Live, then REC to insert a snapshot after the current cue. The port caches its last frame, so check the source before recording. Use Save All to persist. Edit labels, waits and fades on LS_Demo in the Content Browser. Back up the asset before changing the demo.
4. For a physical console configure the Console input in Project Settings → DMX for the correct network adapter, protocol and universe mapping. Leave Send to rig and project DMX sending off for visualization.

## Fixture profiles

The sample Studio11.gdtf is a minimal synthetic channel map for this reader. The supported profile subset is one DMX break, RGB additive channels, dimmer, optional white, simple shutter, zoom and 8/16-bit pan and tilt. Set physical travel and beam ranges in Details. For a different compatible mode, select CueFixture actors and run this in the Unreal console, replacing the file and mode as needed.

```
py "G:/Unreal engine/CueStack/Scripts/patch_selected.py" "G:/Unreal engine/CueStack/Scripts/Studio11.gdtf" "Studio" 1 1
```

The last numbers are universe and start address. Actors are ordered by label. Check for collisions with unselected heads. Existing cue bytes remain unchanged. This is a modeled stage with approximate spotlights and volumetric fog. The reader does not simulate wheel slots, gobos, calibrated photometry, or multi-cell geometry. Venue import and automatic binding of MVR patches are outside this demo.

## Reproduction

Run `python Scripts/test_demo.py` and run the CueStack group in Unreal Automation. Use `python Scripts/render_demo.py` with the editor closed to capture six demo stills and rebuild Review.html. It assumes the original six cues and uses labels from Scripts/show.py. The optional Unreal Python generator Scripts/build_demo.py **overwrites Stage and LS_Demo**. Only use it on a disposable copy or after backing up your work. The pre-change files are under Saved/BeforeCompletion. Keep that folder if cleaning Saved.
