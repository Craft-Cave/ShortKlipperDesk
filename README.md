<div align="center">
  <img src="templates/cover-empty.png" alt="ShortKlipperDesk — Klipper desktop widget for Windows" width="100%">

  # ShortKlipperDesk

  **Klipper controls on your Windows desktop.**

  Windows 10/11 x64 · Klipper + Moonraker
</div>

ShortKlipperDesk is a compact desktop widget for monitoring and controlling 3D printers through Moonraker. View the camera, adjust supported print settings, run selected macros, pause or stop a print, and configure each printer independently.

## Features

- **Multiple printers:** add and remove printer profiles without a fixed slot limit.
- **Custom widget layout:** select status tiles, discovered devices and public macros. Drag rows in Settings to reorder the tiles.
- **Interactive controls:** adjust nozzle, bed and chamber temperature when available; print speed, flow, fans, lights and other supported Klipper objects. Available controls depend on the printer configuration.
- **Print actions:** context-sensitive pause, resume and stop buttons in the title area. Stopping a print requires confirmation. Optional homing buttons send G28 for all axes or X, Y, XY and Z separately when the printer is idle.
- **Camera and model:** show either source, both, or neither. In combined mode, the camera is shown by default and changes to the model thumbnail on hover.
- **Flexible sizing:** resize the widget and camera region separately. The tile grid adapts to available width and height. Lock the position or toggle always-on-top mode.
- **Windows integration:** Settings appears on the taskbar; widget mode uses the notification area. Optional startup at Windows sign-in.
- **Language:** select Russian or English in **Appearance & startup**. The choice is saved with the application settings. Printer-defined device and macro names are shown as supplied by Moonraker.
- **Recovery:** restart Klipper or its firmware controllers through a dedicated confirmation dialog.

<img src="templates/controls-empty.png" alt="Control panel screenshot" width="100%">

### Camera and model thumbnail

<img src="templates/camera-empty.png" alt="Camera screenshot" width="720">

<img src="templates/model-empty.png" alt="Model thumbnail screenshot" width="720">

### Klipper recovery

<img src="templates/recovery-empty.png" alt="Recovery dialog screenshot" width="720">

## Installation

1. Download `ShortKlipperDesk_Win64.zip` from the [latest release](../../releases/latest).
2. Extract it to a permanent folder and run `ShortKlipperDesk.exe`.
3. Enter a printer name and its Moonraker address in Settings, for example `http://192.168.0.17:7125`.
4. Choose your widget contents and language, then select **Save and apply**.

To update, close the previous process, extract the new archive and start the exe. Settings are stored at `%LOCALAPPDATA%\ShortKlipperDesk\settings.ini`. If the executable is moved while startup is enabled, turn startup off and on again, applying each change.

## Controls

| Action | How to use it |
|---|---|
| Open Settings | Right-click the notification-area icon → Settings |
| Move the widget | Drag its printer name while the position is unlocked |
| Resize | Drag a window edge or corner; drag the divider below the image to resize the camera area |
| Lock position | Select the lock icon in the widget header |
| Toggle always on top | Select the pin icon in the widget header |
| Adjust a value | Select an interactive tile marked with `›` |
| Close one widget | Select `×`; reopen it from the notification area |
| Exit the application | Right-click the notification-area icon → Exit |

The gauge icon in the Contents list indicates a numeric control, the switch icon indicates a toggle, and `▶` indicates a macro. Devices and macros refresh automatically when opening the Contents tab. Unsupported or missing data is shown as `—`.

## Build from source

The release archive includes source code in `source/`. On Windows, install MinGW-w64 x64 with `gcc` and `windres` in `PATH`, then run `source\build.cmd`. The packaged executable does not require an additional runtime.

## Testing and feedback

Automated checks cover core UI and Moonraker logic. Native Windows rendering and taskbar behavior should also be verified on real systems. Please include your Windows version and reproduction steps when reporting issues.
