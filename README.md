# Ultimate NetGuard AIO — C++ Network Security Suite

Professional network monitoring and firewall management for Windows, built with C++14/Qt5.

## Core Features

- **Raw Packet Capture** — Zero dependencies, uses native Windows `SIO_RCVALL`
- **Per-Process Tracking** — Maps packets to PIDs via `GetExtendedTcpTable`/`GetExtendedUdpTable`
- **Firewall Management** — COM API integration with `INetFwPolicy2`
- **Hardware Monitoring** — CPU/RAM/GPU/Temps via PDH + WMI
- **Taskbar Overlay** — Live stats pinned to Windows taskbar
- **Dark/Light Themes** — Real-time QSS theme switching

## Requirements

- **OS**: Windows 7 SP1+ (x86/x64)
- **Qt**: 5.14.2+ with MinGW
- **Privileges**: Administrator (for raw sockets + firewall access)

## Build Instructions

```bash
# 1. Clone repo
git clone <your-repo-url>
cd UltimateNetGuard

# 2. Set Qt environment
set PATH=C:\Qt\5.14.2\mingw73_32\bin;C:\Qt\Tools\mingw730_32\bin;%PATH%

# 3. Generate Makefile
qmake UltimateNetGuard.pro CONFIG+=release

# 4. Build
mingw32-make -j%NUMBER_OF_PROCESSORS%

# Output: release/UltimateNetGuard.exe
```

## Usage

1. Run `UltimateNetGuard.exe` **as Administrator**
2. Allow UAC elevation when prompted
3. Select your network adapter from the Network tab
4. Monitor traffic, manage firewall rules, view hardware stats

## Project Structure

```
UltimateNetGuard/
├── src/
│   ├── core/             # MainWindow + version info
│   ├── network/          # Packet capture + parsing
│   ├── firewall/         # Windows Firewall COM API
│   ├── hardware/         # CPU/RAM/GPU monitoring
│   ├── taskbar/          # Taskbar overlay widget
│   └── ui/               # Qt Designer forms
├── icons/
│   └── app.ico           # Application icon
├── UltimateNetGuard.pro  # qmake project file
└── README.md
```

## License

MIT License — See LICENSE file

## Credits

Inspired by [Ultimate-NetGuard-AIO](https://github.com/alisakkaf/Ultimate-NetGuard-AIO) by Ali Sakkaf
