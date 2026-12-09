# DNS Changer (Tiny Native DNS Switcher for Windows)

**English** | [繁體中文](README.md)

A very small native Windows application for switching the DNS servers used by
local network adapters.

## Features

- **Small footprint**: The current executable is approximately **40 KB**. It
  uses plain C and native Win32 APIs without Electron, .NET, or WebView2.
- **System tray support**: Closing or minimizing the window hides it in the
  Windows notification area.
- **About dialog**: Open the window's top-left system menu to view the app
  icon, name, version, and build date.
- **Tray quick menu**: Right-click the tray icon to switch DNS profiles,
  restore DHCP-assigned DNS, open About, or exit the application.
- **DNS profile management**: Add, edit, and delete profiles containing a
  name, primary DNS server, and optional secondary DNS server.
- **Quick apply**: Select a profile and click **Apply DNS**, or double-click a
  profile to apply it immediately.
- **Default profiles**: The included configuration contains Cloudflare and
  Google Public DNS profiles. Additional profiles can be added in the app.
- **Adapter selection**: The app lists local network adapters such as Wi-Fi
  and Ethernet and lets you choose the target adapter.
- **Portable configuration**: Settings are stored in `dns_changer.ini` next to
  the executable.
- **UAC elevation**: The embedded application manifest requests administrator
  privileges because Windows requires elevation to change adapter DNS
  settings.

## Build Requirements

The project cross-compiles a Windows x86_64 PE executable from Linux with Zig.

| Requirement | Details |
| --- | --- |
| Operating system | Linux x86_64, or WSL2 Debian x86_64 on Windows |
| Shell | Bash 5.x |
| Compiler | Zig **0.14.0** (tested version), with `zig rc` and `zig cc` support |
| Zig location | `~/.local/bin/zig`, or `zig` available through `PATH` |
| Basic utilities | Standard Unix tools such as `dirname` and `ls` |
| Not required | Visual Studio, Windows SDK, .NET SDK, or Node.js |

`build.sh` first checks `$HOME/.local/bin/zig` and falls back to `zig` from
`PATH`.

## Build on Linux or WSL

```bash
# Confirm that Zig is available
zig version

# Build the Windows executable
./build.sh
```

The build produces:

- `dns-changer.exe`: a Windows x86_64 GUI executable, currently about 40 KB.
- `res/resource.obj`: the intermediate Windows resource object produced by
  `zig rc`.

Administrator privileges are not required for the build. They are required
when running the application to change DNS settings on Windows.

## Usage on Windows

1. Copy `dns-changer.exe` to any directory on Windows.
2. Double-click `dns-changer.exe`.
3. **Apply DNS settings**:
   - Select a DNS profile and click **Apply DNS**, or double-click the profile.
   - Click **DHCP (Auto)** to restore DNS settings assigned by the router or
     DHCP server.
4. **Keep the app in the system tray**:
   - Click the window's `X` button to hide it in the notification area.
   - Right-click the tray icon to switch DNS profiles.
   - Click or double-click the tray icon to reopen the main window.
   - Select **Exit** from the tray menu to terminate the application.
