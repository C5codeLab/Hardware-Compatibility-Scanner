# Hardware Compatibility Scanner

<p align="center">
  <strong>A Windows Hardware Detection & Compatibility Analysis Tool</strong>
</p>

<p align="center">
  Built with C++ · Windows WMI · Local CSV Database
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Version-2.1-0078D4?style=for-the-badge" alt="Version 2.1">
  <img src="https://img.shields.io/badge/Language-C++11-00599C?style=for-the-badge&logo=cplusplus" alt="C++11">
  <img src="https://img.shields.io/badge/Platform-Windows-0078D6?style=for-the-badge&logo=windows" alt="Windows">
  <img src="https://img.shields.io/badge/License-MIT-green?style=for-the-badge" alt="MIT License">
</p>

<p align="center">
  <a href="#features">Features</a> •
  <a href="#requirements">Requirements</a> •
  <a href="#installation">Installation</a> •
  <a href="#compatibility-database">Database</a> •
  <a href="#limitations">Limitations</a> •
  <a href="#contributing">Contributing</a>
</p>

---

## Overview

**Hardware Compatibility Scanner** is a Windows-based hardware detection and compatibility analysis tool developed in C++.

The application uses **Windows Management Instrumentation (WMI)** to collect hardware information directly from the operating system and evaluates component compatibility through a local CSV database.

Version 2.1 expands hardware detection beyond basic system information, providing component identification, installed memory analysis, and compatibility checks for multiple hardware categories.

The goal is to make hardware specifications easier to inspect and component compatibility easier to evaluate without relying on external services.

### Key Highlights

- Automatic hardware information collection through WMI.
- Detection of major system components.
- Local database-based compatibility analysis.
- Automatic RAM specification checking for Lenovo model `20354`.
- Interactive console interface.
- No intentional transmission of hardware information to external servers.

## Features

### Hardware Detection

| Component | Detection |
|---|---|
| CPU | Processor identification |
| Motherboard | Manufacturer and model information |
| BIOS | BIOS information |
| RAM | Module detection, capacity, speed and form factor |
| GPU | Graphics adapter identification |
| Storage | Physical disk detection |
| Battery | Battery information |
| Network | Physical network adapter detection |

### Compatibility Analysis

The application supports compatibility checking for:

- RAM
- CPU
- GPU
- Storage devices
- Batteries
- Motherboards
- Network adapters

Compatibility information is retrieved from a local `compatibility.csv` database.

### Additional Capabilities

- Total installed RAM calculation.
- Automatic RAM specification checking for Lenovo `20354`.
- Case-insensitive compatibility matching.
- Safe console input with length limits.
- Repeatable scans without restarting the application.
- Three-state compatibility results: `TRUE`, `FALSE`, and `UNKNOWN`.

## How It Works

The application follows a straightforward workflow:

1. Initializes the Windows COM environment.
2. Connects to Windows Management Instrumentation.
3. Collects available hardware information.
4. Displays a system summary.
5. Allows the user to select a component for compatibility analysis.
6. Retrieves the candidate component model.
7. Searches the local CSV database.
8. Displays the compatibility result.

```text
       HARDWARE COMPATIBILITY SCANNER
                    |
                    v
          Initialize Windows COM
                    |
                    v
              Connect to WMI
                    |
                    v
           Scan System Hardware
                    |
                    v
            Display System Info
                    |
                    v
          Select Hardware Component
                    |
                    v
          Enter Component Model
                    |
                    v
          Search compatibility.csv
                    |
                    v
           Compatibility Result
                    |
          +---------+---------+
          |         |         |
         TRUE      FALSE    UNKNOWN
```

## Requirements

| Requirement | Minimum |
|---|---|
| Operating System | Windows 10 or newer |
| Compiler | MinGW-compatible GCC |
| C++ Standard | C++11 |
| WMI | Windows Management Instrumentation enabled |
| IDE | Dev-C++ or Visual Studio Code |

### Supported Development Environments

- **Dev-C++ 5.11 or newer**
- **Visual Studio Code + MinGW-w64**

VS Code is recommended for editing, debugging, Git integration, and project management.

---

## Installation

### 1. Clone the Repository

```bash
git clone https://github.com/M5CodeLab/Hardware-Compatibility-Scanner.git
```

Navigate to the project directory:

```bash
cd Hardware-Compatibility-Scanner
```

### 2. Project Structure

The current repository structure:

```text
Hardware-Compatibility-Scanner/
│
├── hardware.cpp
├── compatibility.csv
├── README.md
├── CHANGELOG.md
├── LICENSE
└── .gitignore
```

---

## Build and Run

### Option 1: Dev-C++

#### Step 1. Install Dev-C++

Install Dev-C++ 5.11 or a newer version that includes MinGW.

Choose Full Installation if available.

#### Step 2. Open the Source File

Open:

```text
hardware.cpp
```

Alternatively, create a new Console Application project and add the source file.

#### Step 3. Enable C++11

Dev-C++ may use an older C++ standard by default.

Navigate to:

```text
Tools → Compiler Options
```

Enable:

```text
Add the following commands when calling the compiler
```

Add:

```text
-std=c++11
```

You can also use:

```text
-std=gnu++11
```

#### Step 4. Configure Linker Libraries

The project uses Windows COM and WMI APIs.

Navigate to:

```text
Project → Project Options → Parameters
```

Under the Linker section, add:

```text
-lole32 -loleaut32 -luuid -lwbemuuid
```

If unresolved symbols occur, try:

```text
-lwbemuuid -lole32 -loleaut32 -luuid
```

Library ordering can matter when linking with MinGW.

#### Step 5. Compile and Run

Press:

```text
F11
```

Or use:

```text
Execute → Compile & Run
```

---

### Option 2: Visual Studio Code + MinGW-w64

VS Code does not include a C++ compiler. MinGW-w64 must be installed separately.

#### Step 1. Install MSYS2

Download MSYS2:

https://www.msys2.org/

Open the MSYS2 UCRT64 terminal and execute:

```bash
pacman -S --needed base-devel mingw-w64-ucrt-x86_64-toolchain
```

#### Step 2. Configure PATH

Add the following directory to your Windows PATH:

```text
C:\msys64\ucrt64\bin
```

Open a new terminal and verify:

```bash
g++ --version
gdb --version
```

Both commands should display version information.

#### Step 3. Install the C++ Extension

In VS Code:

1. Open Extensions using `Ctrl + Shift + X`.
2. Search for `C/C++`.
3. Install the Microsoft C/C++ extension.

#### Step 4. Open the Project Folder

Open the repository root directory:

```text
Hardware-Compatibility-Scanner/
```

Do not open only the source file.

#### Step 5. Configure VS Code

Create a directory:

```text
.vscode/
```

Add the following configuration files.

**.vscode/tasks.json**

```json
{
  "version": "2.0.0",
  "tasks": [
    {
      "label": "build hardware scanner",
      "type": "shell",
      "command": "g++",
      "args": [
        "-std=c++11",
        "-g",
        "-Wall",
        "-Wextra",
        "${workspaceFolder}/hardware.cpp",
        "-o",
        "${workspaceFolder}/hardware.exe",
        "-lole32",
        "-loleaut32",
        "-luuid",
        "-lwbemuuid"
      ],
      "options": {
        "cwd": "${workspaceFolder}"
      },
      "problemMatcher": ["$gcc"],
      "group": {
        "kind": "build",
        "isDefault": true
      }
    }
  ]
}
```

**.vscode/c_cpp_properties.json**

```json
{
  "configurations": [
    {
      "name": "Win32",
      "includePath": [
        "${workspaceFolder}/**",
        "C:/msys64/ucrt64/include/**"
      ],
      "defines": [
        "_DEBUG",
        "UNICODE",
        "_UNICODE"
      ],
      "compilerPath": "C:/msys64/ucrt64/bin/g++.exe",
      "cStandard": "c11",
      "cppStandard": "c++11",
      "intelliSenseMode": "windows-gcc-x64"
    }
  ],
  "version": 4
}
```

**.vscode/launch.json**

Optional configuration for debugging with GDB:

```json
{
  "version": "0.2.0",
  "configurations": [
    {
      "name": "Debug Hardware Scanner",
      "type": "cppdbg",
      "request": "launch",
      "program": "${workspaceFolder}/hardware.exe",
      "args": [],
      "stopAtEntry": false,
      "cwd": "${workspaceFolder}",
      "environment": [],
      "externalConsole": true,
      "MIMode": "gdb",
      "miDebuggerPath": "C:/msys64/ucrt64/bin/gdb.exe",
      "preLaunchTask": "build hardware scanner",
      "setupCommands": [
        {
          "description": "Enable pretty-printing for GDB",
          "text": "-enable-pretty-printing",
          "ignoreFailures": true
        }
      ]
    }
  ]
}
```

Adjust the compiler and debugger paths if MinGW is installed in another location.

#### Step 6. Build and Run

Build:

```text
Ctrl + Shift + B
```

Run the application from the project root:

```powershell
.\hardware.exe
```

**Important:** The program reads `compatibility.csv` from its working directory. Run it from the repository root or place the CSV file beside the executable.

---

## Compatibility Database

The application uses a local CSV file:

```text
compatibility.csv
```

This database stores component compatibility information.

### CSV Format

```csv
Component,ComputerModel,CandidateModel,Compatible,Notes
ram,20354,EXAMPLE-RAM-001,TRUE,Verified specification
cpu,20354,EXAMPLE-CPU-001,TRUE,Verified record
gpu,20354,EXAMPLE-GPU-001,FALSE,Incompatible record
```

The entries above are illustrative examples, not verified compatibility recommendations.

### Supported Components

| Component Value | Description |
|---|---|
| `ram` | Memory modules |
| `cpu` | Processors |
| `gpu` | Graphics adapters |
| `storage` | Physical storage devices |
| `battery` | Laptop batteries |
| `motherboard` | Motherboards |
| `network` | Physical network adapters |

### Database Fields

| Field | Description |
|---|---|
| `Component` | Hardware category |
| `ComputerModel` | Target computer model reported by WMI |
| `CandidateModel` | Exact component model or part number |
| `Compatible` | `TRUE` or `FALSE` |
| `Notes` | Additional compatibility information |

### Database Rules

- `ComputerModel` should match the model reported by `Win32_ComputerSystem.Model`.
- `CandidateModel` should contain the exact component model or part number.
- `Compatible` must be `TRUE` or `FALSE`.
- Lines beginning with `#` are ignored.
- Only verified compatibility records should be added.

**Important:** Incorrect database records can produce misleading results. Verify compatibility information before adding it.

---

## Compatibility Results

The scanner uses a three-state result system.

| Result | Meaning |
|---|---|
| `TRUE` | A matching compatible record or supported specification profile was found. |
| `FALSE` | A matching incompatible record was found. |
| `UNKNOWN` | No sufficient verified compatibility information was found. |

### Understanding UNKNOWN

`UNKNOWN` does not mean incompatible.

It simply means that the application does not have enough verified information to determine compatibility.

This distinction is important because hardware compatibility cannot always be determined from model names alone.

---

## Automatic RAM Specification Checking

Version 2.1 includes automatic RAM specification checking for:

**Lenovo Model: `20354`**

The application can inspect available RAM module information through WMI and SMBIOS-related properties, including:

- Memory capacity
- Memory speed
- Memory form factor
- SMBIOS memory type
- Total installed RAM

Automatic RAM specification checking is currently limited to this Lenovo model.

Other computer models can use the CSV compatibility database when verified records are available.

---

## Technologies Used

| Technology | Purpose |
|---|---|
| C++11 | Core application development |
| Windows API | Windows system integration |
| WMI | Hardware information collection |
| COM | Communication with WMI |
| STL | Data handling and standard utilities |
| CSV | Local compatibility database |
| MinGW-w64 | Compilation |

---

## Limitations

The application is designed for hardware identification and compatibility assistance, not professional hardware certification.

Current limitations include:

- Windows-only implementation.
- WMI may return incomplete or inaccurate hardware information.
- GPU memory values reported through WMI may be unreliable.
- Network adapter speed information may be inaccurate; values above 100 Gbps are filtered.
- Compatibility checks depend on the accuracy of the local CSV database.
- Automatic RAM specification checking is currently limited to Lenovo model `20354`.
- A database match is not a physical hardware test.
- Physical dimensions, connector compatibility, power requirements, and electrical characteristics cannot always be independently verified.

Always verify important specifications using official manufacturer documentation.

---

## Privacy and Security

Hardware Compatibility Scanner collects system information locally using Windows Management Instrumentation.

The current implementation does not intentionally transmit hardware information to external servers.

The application:

- Does not modify hardware configurations.
- Does not install or update drivers.
- Does not intentionally upload system information.
- Does not require an online compatibility database.

The compatibility database is stored locally in `compatibility.csv`.

---

## Troubleshooting

### Dev-C++: Undefined Reference Errors

Example:

```text
undefined reference to CLSID_WbemLocator
```

Make sure the following libraries are included in the Linker settings:

```text
-lole32 -loleaut32 -luuid -lwbemuuid
```

If necessary, try placing `-lwbemuuid` first.

### Dev-C++: to_string is not a member of std

C++11 is not enabled.

Add:

```text
-std=c++11
```

to the compiler options.

### VS Code: g++ is not recognized

MinGW is not configured correctly in PATH.

Add:

```text
C:\msys64\ucrt64\bin
```

Restart VS Code and verify:

```bash
g++ --version
```

### hardware.exe Is Missing

Check the build output in the VS Code terminal.

Common causes:

- Incorrect compiler path.
- Missing linker libraries.
- Incorrect source file path.
- Compilation errors.

### compatibility.csv Not Found

Make sure `compatibility.csv` is located in the application's working directory.

Run the executable from the repository root:

```powershell
.\hardware.exe
```

---

## Roadmap

Planned improvements and possible future development:

- [x] Windows hardware detection
- [x] CPU identification
- [x] RAM detection
- [x] Motherboard identification
- [x] BIOS detection
- [x] Battery detection
- [x] Local CSV database
- [x] Basic compatibility analysis
- [x] GPU detection
- [x] Storage detection
- [x] Network adapter detection
- [x] RAM compatibility database support
- [x] CPU compatibility database support
- [x] GPU compatibility database support
- [x] Improved hardware identification
- [ ] Expanded automatic RAM profiles
- [ ] Larger verified compatibility database
- [ ] Online compatibility database
- [ ] Graphical user interface
- [ ] Linux support

*Roadmap items represent development goals and do not necessarily indicate that the functionality is already implemented.*

---

## Contributing

Contributions, suggestions, bug reports, and verified compatibility records are welcome.

To contribute:

1. Fork this repository.
2. Create a new branch.
3. Implement your changes.
4. Test your changes on supported Windows systems.
5. Submit a Pull Request.

Please include relevant hardware information and testing details when reporting compatibility issues.

---

## Disclaimer

Hardware Compatibility Scanner is an educational and informational software project.

Compatibility results depend on hardware information reported by Windows and the accuracy of the local database.

A `TRUE` result should not be considered an independent hardware certification or a guarantee of successful installation.

Always verify component specifications and compatibility using official manufacturer documentation before purchasing or installing hardware.

---

## License

This project is licensed under the **MIT License**.

See [LICENSE](LICENSE) for details.

---

<p align="center">
  Developed by <a href="https://github.com/C5codeLab">C5codeLab</a>
</p>

<p align="center">
  <strong>Hardware Compatibility Scanner v2.1</strong>
</p>

<p align="center">
  <sub>Built with C++ · Powered by Windows WMI · Since 2026</sub>
</p>
