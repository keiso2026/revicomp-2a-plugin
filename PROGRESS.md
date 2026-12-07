# ReviComp 2A - Progress

## 2026-12-07 - v1.0.1 source fix: A/B copy button label (Mac build NOT started)

- Bug reported by the user on 2026-12-07 with a Studio One
  screenshot: the A->B copy button between the A and B buttons
  displayed "..." instead of the arrow. The button text was the
  U+2192 arrow (fromUTF8 "\xe2\x86\x92") at only 22 px wide; the
  DAW/font environment fell back to an ellipsis-like rendering.
  The user approved using ">" if the arrow cannot be shown.
- Fix (Source/PluginEditor.cpp):
  - Button text changed to the ASCII string ">"
    (setButtonText (">")); setTitle/setTooltip "Copy A to B"
    kept unchanged.
  - Copy button widened 22 -> 28 px in resized().
  - Layout comment updated. New selector-row budget:
    Preset label 56+6 + combo 200 + gap8 + A26+4+copy28+4+B26
    = 358, plus ON toggle 76 + gap8 = 442 <= 608 (was 436).
    All other rows unchanged; nothing overflows.
- Version bumped 1.0.0 -> 1.0.1 in CMakeLists.txt
  (project(ReviComp2A VERSION 1.0.1); the test harness version
  and its JucePlugin_VersionString were aligned to 1.0.1 too).
  The GUI version label reads ProjectInfo::versionString, so it
  shows "v1.0.1" automatically - no hard-coded label change.
- README.md: added a Changelog section with the v1.0.1 entry.
- Local Linux verification (2026-12-07): rebuild in the existing
  build/ tree (Release, single job) - exit 0; VST3, Standalone
  and the test harness all built. DSP test harness re-run:
  ALL TESTS PASSED, exit 0 - 29 PASS lines / 0 FAIL, the same
  PASS count as the v1.0.0 run (the "28 checks" figure used in
  earlier entries counted one check differently; no check was
  added or removed). Source/binary greps confirm the fix:
  PluginEditor.cpp line 40 is now setButtonText (">") with no
  U+2192 bytes left in the file, resized() line 212 uses 28 px,
  and the built binaries carry JucePlugin_VersionString "1.0.1"
  (VersionCode 0x10001), so the GUI version label - which reads
  ProjectInfo::versionString - will display "v1.0.1".
- NOT done (by instruction): no GitHub push, no Mac build.
  Changed files for the parent to upload via the browser route:
  Source/PluginEditor.cpp, CMakeLists.txt, README.md,
  PROGRESS.md.

## 2026-12-07 (night) - Push blocked again: app integration has no write access to this repo

- Repo was initialized via the web UI as planned: main has 1 commit
  (c96eff1662c7afa1c15575560ff4048b0f3081cc, "Add README file for
  revicomp-2a-plugin", placeholder README "# revicomp-2a-plugin").
  Read access via the connector works (list_commits /
  get_file_contents confirmed).
- The 13-file snapshot push (105,603 bytes, manifest
  /tmp/revicomp2a-paths.bin) was attempted and FAILED at tree
  creation: "POST .../git/trees: 403 Resource not accessible by
  integration". A follow-up single-file create_or_update_file
  (CMakeLists.txt) failed with the same 403 on the Contents API.
  So BOTH write paths are denied for this repository - unlike the
  empty-repo case, this is not an initialization problem.
- Repo re-checked after both attempts: head is still the initial
  commit c96eff1, no snapshot commit was created, the snapshot
  sync record was NOT advanced, and no Actions run has started.
- Likely cause: the Muse GitHub App installation does not cover
  this newly created repository with Contents write permission
  (the repo was created after the app installation / repository
  selection). NEXT STEP: add keiso2026/revicomp-2a-plugin to the
  Muse GitHub App installation's repository access (or grant
  Contents: Read and write), then re-run the same snapshot push;
  everything else (payload, workflow, verification plan) is ready.
  Alternative fallback: upload the 13 files via the signed-in
  GitHub web UI, as was done for repo creation/initialization.

## 2026-12-07 (late evening) - Push blocked: connector cannot initialize an empty repo

- Repo keiso2026/revicomp-2a-plugin now exists (Public, created via
  the signed-in browser), confirmed EMPTY before the push attempt
  (list_commits: 409 "Git Repository is empty", default branch
  main, no prior snapshot sync record).
- push-files of the prepared 13-file snapshot (105,603 bytes) was
  attempted and FAILED during provider initialization:
  "failed to initialize repository: failed to create initial file:
  PUT .../contents/README.md: 403 Resource not accessible by
  integration". A follow-up single-file create_or_update_file for
  README.md failed with the same 403 - the Muse GitHub App
  integration cannot write via the Contents API, which is what
  empty-repo initialization uses. (Pushes to repos that already
  have commits use the Git data API and worked for other plugins.)
- Repo re-checked after both attempts: still empty (409). No
  commit was created, the snapshot sync record was NOT advanced,
  and no Actions run has started.
- NEXT STEP (browser route, same as repo creation): initialize the
  repo with one commit via the GitHub web UI (e.g. "Add file ->
  Create new file" README.md, or upload a file) while signed in.
  Once the repo has a first commit, re-run the connector
  push-files snapshot; the remaining 13-file push, Actions build,
  artifact check and vtool minos verification can then proceed.

## 2026-12-07 (evening) - Build resumed after reconnection; repo creation needs the browser route

- The user reconnected GitHub (connector status: connected,
  account keiso2026) and repository access was verified
  (keiso2026/revicomp-76-plugin found). The build resumed.
- keiso2026/revicomp-2a-plugin confirmed NOT existing
  (search: 0 results; get_file_contents: 404 Not Found).
- Creating it via the GitHub connector failed:
  create_repository returned 403 "Resource not accessible by
  integration" - the Muse GitHub App integration cannot create
  new user repositories. This is the same limitation hit with
  ReviComp 76, whose repo was created via the signed-in browser
  route instead. So: the repo must be created (Public, name
  "revicomp-2a-plugin") via the browser route / by hand first;
  after that, the connector push can proceed.
- Push payload is fully prepared and validated: 13 files,
  105,603 bytes total, all UTF-8 (CMakeLists.txt, LICENSE,
  README.md, SPEC.md, PROGRESS.md, Source x6, Test/TestMain.cpp,
  .github/workflows/build-mac.yml), excluding build/ and the
  local build-*.log files. NUL-delimited manifest was prepared
  at /tmp/revicomp2a-paths.bin (ephemeral; regenerate if gone).
- No Actions run has started yet (nothing pushed). Mac build,
  artifact check and vtool minos verification remain pending
  repo creation.

## 2026-12-07 - Mac build attempt BLOCKED (GitHub connector not connected)

- The user instructed (via main chat, relayed 2026-12-07) to start
  the Mac build that had been on hold. Pre-build checks all passed:
  CMakeLists.txt has CMAKE_OSX_DEPLOYMENT_TARGET=10.13 BEFORE
  project(), COMPANY_NAME "keiso" (lowercase), manufacturer Keis,
  plugin code RC2A, bundle com.keiso.revicomp2a, version 1.0.0,
  formats VST3/AU/Standalone, universal binary via workflow
  CMAKE_OSX_ARCHITECTURES="arm64;x86_64"; LICENSE is AGPLv3; GUI
  title is "ReviComp 2A" only and the version label uses
  ProjectInfo::versionString; workflow uses macos-15-intel, sets
  the deployment target, and its vtool minos step fails on
  empty/unparseable output; the workflow YAML parses.
- BLOCKER: `/opt/hatch/bin/github status` returned
  auth_status "not_connected" (authenticated: false). Per the
  build instructions, work stopped there: no repository was
  created, nothing was pushed, and no Actions run was started.
  The build can proceed as soon as the GitHub connector is
  reconnected.

## 2026-12-03 - v1.0.0 source implemented (Mac build NOT started)

- SPEC.md v0.1 approved by the user on 2026-12-03
  ("おすすめのまま進めて" - proceed as recommended). The user
  explicitly instructed that the Mac build waits for a later,
  separate instruction. No GitHub repository was created, nothing
  was pushed, and no GitHub Actions workflow was run. The workflow
  file exists locally only (.github/workflows/build-mac.yml,
  macos-15-intel, deployment target 10.13 also set in the workflow,
  vtool minos check fails on empty/unparseable output).
- Project created in ~/workspace/vst-revicomp-2a/ :
  CMakeLists.txt (CMAKE_OSX_DEPLOYMENT_TARGET=10.13 set BEFORE
  project(), JUCE 8.0.10, vendor keiso, manufacturer code Keis,
  plugin code RC2A, bundle ID com.keiso.revicomp2a, formats
  VST3/AU/Standalone, version 1.0.0), LICENSE (AGPLv3), README.md,
  Source/{PluginProcessor,PluginEditor,ParameterSnapshot,OptoDSP},
  Test/TestMain.cpp.
- DSP (per SPEC sections 3-4): opto cell with fixed ~10 ms attack;
  two release branches (fast tau ~86.6 ms = 60 ms half-recovery,
  slow tau 0.5-4.0 s) combined 50/50; the slow branch's tau is
  driven by a memory charge that accumulates with GR depth x
  duration (charge tau ~1.2 s, decay tau ~4 s) - the optical
  memory. Peak Reduction 0-100 % (default 30 %) lowers the
  effective threshold (-6 dBFS at 0 % to -30 dBFS at 100 %);
  Compress ratio ~3:1, Limit ~20:1; Gain 0 to +40 dB; Mix default
  100 %; gentle tanh saturation (drive 1.2) in a 2x oversampled
  stage only; stereo-linked GR; VU-like GR meter ballistics;
  ON/OFF ~40 ms crossfade with DSP running while bypassed;
  parameter smoothing (5 ms); ScopedNoDenormals; oversampler
  latency reported via setLatencySamples. Sample rates 44.1-192 k
  (coefficients derived from the actual sample rate).
- GUI (per SPEC section 6): 640x400, title "ReviComp 2A" only,
  two big knobs (Peak Reduction, Gain), Compress/Limit buttons,
  Mix knob, preset selector + A / A->B copy / B buttons, GR meter
  always visible, ON toggle, version label bottom-right taken
  from ProjectInfo::versionString (project version, not
  hard-coded).
  Layout budget (padding 16, inner 608x368):
  vertical 30+6+28+10+130+8+110 = 322 <= 368 (46 px spare);
  selector row 352 + ON 76 + gap 8 = 436 <= 608;
  row A 2 x 304 = 608; row B 180+248+180 = 608;
  mode cell 110+8+110 = 228 <= 248. Nothing overflows.
- Presets: the 12 factory presets from SPEC section 5, user
  preset save/delete shown as "User: <name>" (JSON files under
  user app data keiso/ReviComp 2A/User Presets, message-thread
  file IO only), A/B comparison with A->B copy, snapshots
  persisted in the plugin state.

## Verification (Linux local build, code check only)

- Configure + build: PASS (Release, local JUCE 8.0.10 source
  reused via FETCHCONTENT_SOURCE_DIR_JUCE; X11 headers/libs from
  ~/workspace/x11-headers). Artefacts produced:
  build/ReviComp2A_artefacts/Release/VST3/ReviComp 2A.vst3 and
  .../Standalone/ReviComp 2A, plus the test harness.
  Note: one parallel build attempt was OOM-killed in the test
  target; the single-job rebuild completed cleanly (exit 0).
- DSP sanity tests (Test/TestMain.cpp, 28 checks): ALL PASSED.
  Key numbers (48 kHz):
  - GR vs Peak Reduction (0.5-amp sine): PR 20 % -> -2.39 dB,
    PR 80 % -> -12.07 dB.
  - Compress vs Limit (PR 60 %): -8.86 dB vs -12.64 dB.
  - Optical memory: memory charge after a 0.1 s burst = 0.078,
    after a 3 s deep burst = 0.918. GR at burst end: short
    -15.30 dB, long -15.51 dB. After silence: at +0.5 s short
    -9.31 dB vs long -11.29 dB (long lingers 1.98 dB more); at
    +1.0 s short -7.74 dB vs long -10.51 dB (2.77 dB more).
    History dependence is measurable, as required.
  - Short burst recovers substantially within 0.5 s
    (-15.30 -> -9.31 dB, fast component).
  - Bypass is dry-only: output RMS 0.3508 vs dry 0.3536
    (within tolerance; residual is the 40 ms crossfade head).
  - No NaN/inf in any render; factory preset application,
    snapshot JSON round-trip, user preset file round-trip,
    A/B switching/auto-keep/state persistence and A->B copy all
    passed.

## Not done (by instruction / by design)

- (Superseded 2026-12-07: Mac build DONE, Run #1 success, minos
  verified - see the latest entry at the end of this file.)
- DAW check by the user: pending.

## 2026-12-07 - Mac build Run #1: SUCCESS (monitored via public API)

- GitHub Actions Run #1, run id 47786083871, head sha
  b09a043fdf1d3ef9aaa6da2b343d2e5c6bbc3f08.
  URL: https://github.com/keiso2026/revicomp-2a-plugin/actions/runs/47786083871
- Conclusion: success. Created 2026-12-07T09:03:10Z, completed
  2026-12-07T09:11:03Z (duration ~7 min 53 s).
- Job "build": all steps succeeded, including step 5 "Verify
  minimum macOS version (minos, fail if above target or
  unreadable)", "List built artefacts", "Package artefacts into
  a zip" and "Upload artefacts".
- Artifact (via public API): name "ReviComp2A-macOS",
  size 13,158,837 bytes, not expired
  (expires 2027-03-07T09:03:10Z).
- Still unverified from the public API (logs/artifact download
  need auth): the exact vtool minos values per arch/format
  (targets Intel 10.13 / Apple Silicon 11.0) and the artifact's
  internal file list (VST3 / AU / Standalone). Step 5 passing
  means no minos was above target or unreadable, per the
  workflow design, but the exact measured values still need
  confirmation via the signed-in browser.
- DAW check by the user: still pending delivery.
- Note: the "Not done" section above predates this build and is
  superseded by this entry. This update was recorded locally
  only and was NOT pushed.

## 2026-12-07 - Mac build SUCCESS (verified via signed-in browser)

- Repo created via signed-in browser (connector cannot create repos):
  https://github.com/keiso2026/revicomp-2a-plugin (Public). Initial
  commit via browser (placeholder README), then all 13 files uploaded
  via the browser route in 4 commits (latest b09a043) - the user
  chose the browser route because every connector write popped an
  approval card, and the connector also had no write access to this
  newly created repo (not in the GitHub App's repository selection).
- Actions Run #1 SUCCESS (macos-15-intel, 7m53s):
  https://github.com/keiso2026/revicomp-2a-plugin/actions/runs/47786083871
  All steps succeeded, including the minos verification step.
- Artifact: ReviComp2A-macOS, 12.5 MB (13,158,837 bytes), contains
  ReviComp 2A.vst3 and ReviComp 2A.component (AU) - confirmed in the
  build log's artefact listing. The Standalone app was built and its
  binary passed minos verification, but the packaging step's listing
  showed only the VST3 and AU (same delivery shape as other plugins).
- vtool minos (real values read from the log, none blank):
  VST3 / AU / Standalone all Intel 10.13 / Apple Silicon 11.0.
- DAW check by the user: pending.

## 2026-12-07 - README install section rewritten (local only)

- The user pointed out the README's Install section was abbreviated
  (xattr shown with a "<path to the plugin>" placeholder) unlike the
  other plugins. Rewrote it in the ReviComp 76 style: Japanese
  step-by-step (build / download artifact / install paths table /
  copy-paste-ready xattr commands with the real plugin paths /
  DAW check), and updated the Status line to "v1.0.0 Mac build
  succeeded 2026-12-07, DAW check pending".
- GitHub reflection is deferred to the next build push (a README-only
  push would trigger a full rebuild; same handling as the ReviVerb QR
  README fix). Local README is the master until then.
