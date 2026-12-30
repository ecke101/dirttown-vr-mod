Dirt Town VR Mod
================

Play **Dirt Town** or **Dirt Town Demo** in VR with OpenXR stereo, head
tracking and VR controllers. The mod hooks the game in memory.

.. image:: docs/images/launcher.png
   :alt: Dirt Town VR launcher on Linux with launch, headset detection and display controls.
   :width: 740

Run
---

You need Dirt Town or its demo, a headset and a PC OpenXR runtime. Supported
platforms are Windows x64 and Linux x86-64. Linux also needs Steam, Proton with
OpenXR support, GTK 3 and the native OpenXR loader. No Python installation is
needed.

1. Download and extract the package for your platform from `Releases
   <https://github.com/ecke101/dirttown-vr-mod/releases>`_.
2. Connect your headset and start your OpenXR runtime. Close Dirt Town if it
   is already running.
3. Run ``dirttown-vr.exe`` on Windows or ``./dirttown-vr`` on Linux. Select
   the **Dirt Town** folder if the launcher is still set to the demo.
4. Click **Detect headset**, choose a render resolution, then **Launch VR**.
   Start at **50–75%** if performance is poor.
5. Put on your headset and select a site in the main menu. Menus and in-game
   dialogs appear automatically in VR. The gameplay HUD starts hidden.

The launcher remembers your preferences. If the view tilting with the vehicle
makes you uncomfortable, tick **Lock horizon** to keep the horizon level.
Tick **Disable seat travel** to stop the sprung driver seat bouncing the view.

Key controls
------------

* Press **F4** or hold **left grip** and tap **B / right secondary** to
  show or hide the gameplay HUD in the headset.
* **F5**: toggle VR. **F8**: toggle horizon lock. **F9**: recenter.
  **F11**: toggle antialiasing (off by default).
* **Left stick**: move, drive and steer. **Right stick**: look while walking;
  control the blade or bucket in a dozer or loader.
* **Y / left secondary**: enter or exit. **X / left primary**: interact.
  **B / right secondary**: toggle grade hold.
* **Right-stick click**: change camera. **Both stick clicks**: pause/menu.
* In **menus and dialogs**, point with the right controller and press its trigger
  or primary button to click. Use the other stick to scroll and the pointing
  controller's secondary button to go back.
* Press **F7** or **left grip + right primary** to open or close the task card.
* On foot, hold **right grip** to show the tool belt. Flick the **right stick**
  left or right to switch tools. Release the grip to hide the belt.

Use **Controller settings...** to edit bindings, then restart the game.
See the `full controls and reference <docs/reference.rst>`_ for dozer blade
adjustments, controller profiles and eye-distance shortcuts.

Compatibility and troubleshooting
---------------------------------

* Hook installation verified for **Dirt Town** build **27700264** (Steam beta
  ``staging5``), earlier builds **27535554**, **27489676**, **27366926**,
  **27290801**, **27184849** and **27140130**, and **Dirt Town Demo** builds
  **26658761** and **26690600**.
* The mod locates its hooks automatically at launch. Updates can move the hook
  addresses and still work if the required code and layouts match. A build
  that fails these checks is rejected before the game starts.
* Physical VR testing covered both editions with **Pico 4 through
  WiVRn/Proton on Linux**.
* The game and VR runtime must use the **same GPU**. Leave the graphics backend
  on **Automatic** to start; the D3D11 fallback is experimental.
* Open **Troubleshooting & controls** in the launcher to **Test headset**,
  **Test graphics** or **Open logs**.

For command-line options, runtime overrides, log locations and building from
source, see the `reference <docs/reference.rst>`_.
