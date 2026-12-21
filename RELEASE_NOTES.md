Plugins are now listed under the vendor name **World Is Bond** in your DAW (Logic: AU Instruments > World Is Bond). Existing projects keep working.

**Install on Mac without the Apple warning:** quit your DAW, open Terminal and paste:

```
curl -fsSL https://raw.githubusercontent.com/armyzennbeats-sys/cordz/main/install.sh | bash
```

This installs or updates **LowRoll**, **LowFlow** and **Cordz**. Then rescan plugins in your DAW
(FL Studio: Options > Manage plugins > Find installed plugins).

If you download `Cordz-macOS.zip` with a web browser instead, run this after copying the plugin:

```
xattr -cr ~/Library/Audio/Plug-Ins/VST3/Cordz.vst3
```

Checked on every build with pluginval (strictness 7), auval -strict and the Steinberg VST3 validator.
