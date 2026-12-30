Dirt Town VR reference
======================

See the `README <../README.rst>`_ for downloads and launch instructions.

Advanced setup
--------------

The launcher contains its VR DLL, helpers, default controls and licences,
and extracts them to a private cache.

The active OpenXR runtime is used by default. The optional runtime-manifest
field overrides it for this launch without changing the system selection.
On Linux, the override uses a private XDG configuration overlay so Proton's
Windows loader can keep its OpenXR bridge.

Graphics **auto** chooses D3D12 when advertised by the runtime, otherwise D3D11
through D3D11On12 or shared textures. The D3D11 fallback remains experimental
and requires working graphics interoperability. Both the game and VR runtime
must use the same GPU. Other runtimes
and headsets require testing; OpenXR support alone is not a compatibility claim.

Rendering options
-----------------

* **Alternate-eye rendering** draws one eye per game frame and reuses the other
  eye's latest image with its original pose. Both views use the asymmetric
  field of view reported by the headset. By default, both eyes update on every
  game frame.
* **Dynamic resolution** lowers the game render resolution after sustained
  missed refresh intervals and raises it when there is headroom. It varies
  between 65% and 100% of the selected render resolution. The OpenXR swapchain
  dimensions stay fixed.
* **Foveated rendering** reduces shading detail toward the edges of each
  eye image in eligible depth-tested scene passes. **Fixed** centers the
  full-detail region on each eye's optical axis. **Eye-tracked** follows gaze
  when the headset and runtime support OpenXR eye gaze and falls back to fixed
  when gaze is unavailable. Both modes require D3D12 variable-rate shading
  tier 2 on the game's graphics device.

These settings are under **Advanced setup** and take effect on launch.
Dynamic resolution and foveated rendering are off by default.

If the mod cannot allocate textures for temporal antialiasing, it turns
antialiasing off for the session and records the error in ``inject.log``.
Press **F11** to retry. If the error returns, lower the render resolution
in the launcher before starting the game again.

Comfort
-------

By default the view follows the game camera, so it pitches with the cab when
a vehicle climbs or descends a slope. **Lock horizon** (under **Display &
controls**) keeps the horizon level with the real world instead. The view
still turns with the vehicle and the game camera's heading. Looking up or down
with the mouse, the VR right stick or a gamepad's right stick still tilts the
view. Looking sideways keeps pitch compensation active. A sudden camera
change clears the previous camera's pitch compensation. On foot
the view follows the game camera's full look range. Recentering (F9) leaves
your look angle alone and uses your head's heading only, so a tilted head at
recenter time does not tilt the world. Mouse look is detected only
while the game window has focus. The setting is off by default and takes
effect on launch; press **F8** in game to switch it on or off. Use
``--horizon-lock`` or ``--no-horizon-lock`` to override it for one launch.

Driver seats ride on a spring, and the cab view rides the seat, so the view
bounces gently up and down while driving. **Disable seat travel** (under
**Display & controls**) holds the seat still, so the view stays fixed to the
cab while the vehicle itself still moves and tilts. It works with or without
horizon lock, is off by default and takes effect on launch. Use
``--disable-seat-travel`` or ``--seat-travel`` to override it for one launch.

Controls
--------

* Press F5 to toggle VR and F8 to toggle horizon lock for this session.
  Press F9 to recenter and F11 to toggle temporal antialiasing.
  Antialiasing is off by default; enable it in the launcher or with F11.
  The headset also recenters after tracking recovery, runtime origin changes,
  loading a scene, entering/exiting a vehicle, and re-enabling VR.
  If the runtime temporarily loses the head pose but still supplies both eye
  poses, the mod uses their midpoint and preserves continuous head movement.
* Shift+F9 / Shift+F5: decrease / increase eye distance in 0.1x steps, from
  0.5x to 2x. A label in the headset shows the value for four seconds.
  1x uses the eye spacing reported by OpenXR. Only eye separation changes;
  leaning and camera orbit keep their normal movement. Resets to 1x on restart.
* Dozer: left stick drives/steers; right stick lifts/rolls the blade.
  Set ``dozer_blade_on_left=1`` under ``[controls]`` in ``controls.ini``
  to use the left stick for the blade and the right stick for driving.
  Left/right triggers angle the blade left/right. Hold the left grip with the
  triggers to adjust forward/back pitch. Triggers do not drive the dozer.
* Walking: left stick moves; right stick turns/looks. Head tracking also works.
* **Right grip** on foot: hold to show the tool belt. Flick the right stick left
  for the previous tool or right for the next one. Return the stick to center
  between selections. Release the grip to hide the belt and keep the selected tool.
* Press **F4** or hold **left grip** and tap **B / right secondary** to toggle
  the gameplay HUD in the headset. It starts hidden each time you launch the game.
* **F7** or **left grip + right primary** toggles the centered task card.
* Wheel loaders: right stick lifts/curls the bucket with analog control,
  independently of camera input and desktop gamepad bindings.
* B/right secondary: toggle grade hold. Leave it off for manual blade control.
* Y/left secondary: enter/exit. X/left primary: interact.
* Right grip + B/right secondary: free tilt. Left grip + Y: tailgate action.
* Hold the dozer's drive stick click and move the blade stick for blade angle/pitch.
* Right-stick click: change camera. In a dozer, click the blade stick for this.
  Both stick clicks open the pause menu.
* Triggers and grips otherwise follow the game's native vehicle bindings.

The main menu and site browser appear on a panel placed in front of you.
Press F9 to bring the panel back in front of you. In-game dialogs appear
over the stereo scene when the game opens them. The task card shows the current
site's pinned tasks and progress. In the full game, it shows the site's jobs
when no jobs are pinned. The mod enlarges menu and dialog text while VR is
enabled. Text fields use your keyboard.

When enabled, the gameplay HUD follows your view. It shows machine status,
key hints, the job tracker, action wheel, tool bar and prompts. The action
wheel, tool bar and prompts keep their place on the screen. The mod enlarges
corner and edge elements and moves them closer to the centre while leaving
room for the action wheel. The game's own option to hide the HUD hides it
in the headset too. The headset toggle leaves the desktop HUD, menus,
dialogs and task card unchanged.

Point at the panel with your right controller. Use its trigger or primary
button to click, the other stick to scroll, and the pointing controller's
secondary button to go back. The pointer follows your hand-swap setting.
Gameplay controller actions pause while a menu or dialog has input focus.

Bindings are provided for Touch, Pico 4, Index, Vive, Microsoft motion
controllers and Khronos simple controllers. Index uses its left A/B buttons
for the left-primary/secondary actions. Vive uses trackpads for axes, pad clicks
for primary actions, and menu buttons for secondary actions; pad movement is
neutral when untouched. Microsoft motion controllers use thumbsticks, pad
clicks and menu buttons. Simple controllers provide buttons only; use the
keyboard/gamepad for driving. Devices with fewer buttons need keyboard
fallbacks for actions without an equivalent input.

**Controller settings...** opens your saved ``controls.ini``. Set deadzone, grip
threshold, hand swapping, axis inversion or per-profile OpenXR component
bindings there. Restart the game after editing. Controller input is released
when tracking input becomes inactive, VR loses focus, or updates go stale.

The ``[headset_ui]`` section adjusts the main menu, dialogs, task card and HUD.
``panel_distance`` sets the distance in metres (0.75–4.0, default 1.65).
``panel_scale`` multiplies the panel size (0.5–2.0, default 1.0).
``hud_zoom`` enlarges the HUD's corner and edge elements (1.0–3.0, default
1.3). ``hud_spread`` sets how far from the centre they sit, as a share of
their screen position (0.3–1.0, default 0.65). Groups move farther apart
when needed to avoid overlapping.
Changes take effect on the next launch.

The ``[game_tuning]`` section overrides the game's own camera and machine
values as they load, one ``name = number`` per line. Dotted names change camera
tuning, such as ``cab.follow_share``; plain names change a field in every
machine's data, such as ``seat_travel``. ``inject.log`` lists the camera values
and seat values the game loads, and each override it applies. A
``seat_travel`` line here takes precedence over **Disable seat travel**. Changes
take effect on the next launch.

Command line
------------

From the extracted folder::

    dirttown-vr runtime
    dirttown-vr launch
    dirttown-vr --resolution-scale 0.5 --no-controllers launch
    dirttown-vr --alternate-eyes --dynamic-resolution --foveation fixed launch
    dirttown-vr --horizon-lock launch
    dirttown-vr --runtime /path/to/runtime.json launch
    dirttown-vr hook-test --game "/path/to/Dirt Town"
    dirttown-vr probe
    dirttown-vr gpu-test

Use ``./dirttown-vr`` on Linux or ``dirttown-vr.exe`` on Windows. ``--game``
selects the game directory; ``--proton`` selects a Linux Proton executable.
``--graphics d3d12`` or ``d3d11`` selects a graphics path. **Open logs** opens
the log folder. **Test headset** displays a tracked cube. **Licences** opens
the bundled dependency notices.
``--both-eyes``, ``--fixed-resolution`` and ``--foveation off`` override saved
rendering options for the current launch.

On Linux, Proton can try to start SteamVR even when the launcher detects
your headset through WiVRn. When you select a WiVRn runtime manifest, the
launcher uses XRizer from ``/opt/xrizer`` if installed. This applies only to
the launched process and preserves explicit ``VR_PATHREG_OVERRIDE`` and
``VR_OVERRIDE`` settings. For an XRizer installation elsewhere, specify its
OpenVR paths file when starting the launcher::

    VR_PATHREG_OVERRIDE=/path/to/xrizer/openvrpaths.vrpath ./dirttown-vr \
        launch --runtime /usr/share/openxr/1/openxr_wivrn.json

``hook-test`` verifies the detected addresses and installs the hooks with the
game's main thread suspended. It exits before game logic or an OpenXR session
starts. See ``inject.log`` for the detected hook offsets and installer results.
New installations prefer the full game if Steam has both editions. The
launcher uses the Steam app ID and Proton prefix for the edition it detects.

Dirt Town Mod Loader
--------------------

The VR mod recognizes the gameplay UI changes made by
`Dirt Town Mod Loader <https://github.com/veilednet/DirtTownModLoader>`_
when its spawner or another tool needs mouse input. Leave the game's
executable unchanged. The VR mod checks the original UI code on disk and
verifies the loader's changes in memory without undoing them.

The VR shortcuts are the same with or without the loader. F4 toggles the HUD,
F5 toggles VR and Shift+F5 increases eye distance. This leaves F10 and F6
available for the loader's spawner and inspector.

With the game closed, run ``hook-test`` with the loader and mods you normally
use. When the VR mod recognizes the loader's UI changes, ``inject.log`` shows
``Dirt Town Mod Loader gameplay UI verified``. A successful test checks hook
installation only. Try the spawner and your usual controls in a site too.
If startup fails, save ``inject.log`` and ``mods/modloader.log`` from the same
attempt before launching again. Include both logs and the game and loader
versions in your report.

Settings and logs
-----------------

Windows settings and logs are under ``%LOCALAPPDATA%/DirtTownVR``. Linux uses
``$XDG_CONFIG_HOME/dirttown-vr-mod`` for settings and
``$XDG_STATE_HOME/dirttown-vr-mod/logs`` for logs (defaulting to
``~/.config`` and ``~/.local/state``). Existing development settings are
imported from ``.local`` on the first run.

Build and test
--------------

Python is needed only to build and test the source. Install Python 3.10+
and CMake. Windows builds use Visual Studio C++ tools. Linux builds also
need GCC, Ninja, GTK 3 development headers and x86-64 MinGW-w64 11+ with POSIX
thread support. The builder supplies pinned MinGW D3D12 headers for variable-rate
shading::

    python tools/build_vr.py
    python -m unittest discover -s tests -v
    .local/vr/bin/dirttown-vr self-test

Use ``python3`` on Linux and ``.local/vr/bin/dirttown-vr.exe self-test`` on
Windows. The builder downloads hash-verified dependencies and produces the
bundled launchers in ``.local/vr/bin``. ``run.sh`` / ``run.bat`` start these
development builds. Optional packaging is manual with
``python tools/package.py --platform windows`` or ``--platform linux``;
CI builds, tests and uploads packages for both platforms. Hardware VR checks
must run on the target system.

``tools/generate_game_signatures.py`` regenerates the checked-in fingerprints
from the eight reference executables named in its help. It uses Capstone 5.0.7
and pefile 2024.8.26. Building or running the launcher uses the checked-in data.
Set ``DTVR_TEST_FULL_EXE`` to a full-game executable from build 27140130,
27184849, 27290801, 27366926, 27489676, 27535554 or 27700264 (``staging5``) and
install pefile to include the game hook regression cases in the Python test suite.

Checking a Steam update
-----------------------

After building the launcher, run the following from the repository root with
the game closed. Use a Python environment with the comparison dependencies
installed. On Linux, use ``python3`` if needed.

.. code-block:: console

    python -m pip install capstone==5.0.7 pefile==2024.8.26
    python tools/update_game.py

The script reads the installed build ID from Steam's full-game manifest and
runs the local launcher's ``hook-test``. It works on both public and beta
builds. For another Steam library, pass ``--game "/path/to/Dirt Town"``.

* **Exit 0** means hook installation passed. The script saves a local copy
  of the executable in ``.local/game-builds/<build>.exe`` for future comparisons.
  Test gameplay separately with a headset.
* **Exit 2** means comparison finished and needs review. The script writes
  ``report.json``, ``changes.diff`` and ``candidates.inc`` under
  ``.local/game-updates/``. It leaves the game and runtime profiles untouched.
* **Exit 1** indicates an error, such as a missing reference or a Proton
  startup failure. Check the message before changing any signatures.

On signature rejection the script compares against the newest cached build
registered in ``FULL_BUILDS``. Use ``--reference PATH`` to select a different
verified executable. To compare two saved files without launching Proton,
supply the target build ID explicitly.

.. code-block:: console

    python tools/update_game.py --compare-only --reference old.exe --game new.exe --build 27489676

Inspect the proposed function addresses and call operands in ``report.json``.
The diff highlights changes to instructions, stack offsets and object fields.
Check game layouts, input bindings and SDL wiring manually, even if a function
fingerprint matches. Resolve missing or ambiguous routines with
``--overrides FILE`` and rerun the comparison. The file is a JSON object mapping
routine names to relative virtual addresses, e.g. ``{"findDozer": "0xD3E5D0"}``
for build 27489676.

After review, add the verified routines and hash to
``tools/generate_game_signatures.py``, update the checked-in fingerprints and
game profile, rebuild, and rerun the updater and regression tests. Keep local
executables and disassembly out of commits and release packages.

To replay the ``staging5`` update in the Python tests, set
``DTVR_TEST_UPDATE_FROM`` to the build 27535554 executable and
``DTVR_TEST_FULL_EXE`` to the build 27700264 executable. This optional test
uses reviewed overrides for six routines and checks the resulting addresses
and fingerprints against the verified profile. The earlier comparisons from
27290801 to 27489676 and from 27489676 to 27535554 also work.
