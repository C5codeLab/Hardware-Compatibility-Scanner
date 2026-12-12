# Hardware Compatibility Scanner

A C++-based hardware detection and compatibility checking tool for Windows.

Hardware Compatibility Scanner collects information about a computer's hardware and allows users to check whether specific components are listed as compatible with their system using a local compatibility database.

## Overview

The goal of this project is to make hardware compatibility checking easier by combining system information gathering with a database-driven compatibility engine.

The application scans the local computer, displays detected hardware specifications, and allows users to enter a component model to check its compatibility.

## Features

- Automatic system hardware detection.
- Computer manufacturer and model identification.
- CPU detection.
- Motherboard identification.
- BIOS information retrieval.
- Installed RAM capacity detection.
- Battery information detection through WMI.
- Local CSV-based compatibility database.
- Case-insensitive hardware model matching.
- Terminal-based user interface.
- TRUE, FALSE, and UNKNOWN compatibility results.

## How It Works

The application follows three main stages:

### 1. Hardware Detection

The program uses Windows Management Instrumentation (WMI) to retrieve hardware information from the local computer.

### 2. Component Selection

The user selects a hardware category and enters the model of the component they want to check.

Currently supported:
- Battery

### 3. Compatibility Checking

The compatibility engine searches the local CSV database and compares the computer model and component model.

Possible results:

| Result | Meaning |
|---|---|
| TRUE | A matching compatible record was found. |
| FALSE | A matching incompatible record was found. |
| UNKNOWN | No matching database record exists. |

**Important:** Results depend on the accuracy and completeness of the compatibility database. UNKNOWN does not mean incompatible.

## Technologies

- C++
- Windows API
- Windows Management Instrumentation (WMI)
- COM (Component Object Model)
- CSV
- STL

## Requirements

- Windows 10 or Windows 11
- C++ compiler with Windows API and WMI support
- C++11 or newer
- Windows SDK (for MSVC)
- Dev-C++ / MinGW or Visual Studio

## Project Structure

```text
Hardware-Compatibility-Scanner/
│
├── main.cpp
├── compatibility.csv
├── README.md
├── LICENSE
└── .gitignore
```

## Installation

### 1. Clone the repository

```bash
git clone https://github.com/YOUR_USERNAME/Hardware-Compatibility-Scanner.git
```

### 2. Enter the project directory

```bash
cd Hardware-Compatibility-Scanner
```

### 3. Compile

For Microsoft Visual C++ (Developer Command Prompt):

```bat
cl /std:c++17 /EHsc main.cpp /link wbemuuid.lib ole32.lib oleaut32.lib comsuppw.lib
```

For MinGW, try:

```bash
g++ -std=c++17 main.cpp -o hardware.exe -lole32 -loleaut32 -luuid -lwbemuuid
```

Note: Linker configuration may vary depending on your MinGW distribution. The project requires working WMI and COM support.

### 4. Run

```bash
hardware.exe
```

Make sure `compatibility.csv` is located in the application's working directory.

## Compatibility Database

The application uses a CSV file to store known compatibility records.

Example:

```csv
LaptopModel,BatteryModel,Compatible
LENOVO IDEAPAD EXAMPLE,L17M3P52,true
LENOVO IDEAPAD EXAMPLE,BATTERY-EXAMPLE-02,false
DELL LATITUDE EXAMPLE,DELL-BATTERY-01,true
```

### Database Format

| Column | Description |
|---|---|
| LaptopModel | Computer model |
| BatteryModel | Component model |
| Compatible | true or false |

The example records are placeholders and must be replaced with verified hardware compatibility information.

## Privacy

- Hardware information is collected locally.
- No cloud service is required.
- The current implementation does not intentionally upload hardware information.
- Compatibility checks use a local CSV database.

## Current Limitations

This is an early development version.

- Windows-only implementation.
- Battery compatibility checking is currently supported.
- Compatibility results depend on manually maintained database records.
- WMI may not expose complete battery information on every device.
- Hardware model matching is currently based on exact model strings.
- Physical compatibility, voltage, dimensions, connectors, and electrical requirements are not independently verified.

A TRUE result means that the database marks the component as compatible. It is not an independent hardware certification.

## Roadmap

- [x] Basic Windows hardware detection
- [x] CPU identification
- [x] RAM detection
- [x] Motherboard identification
- [x] BIOS detection
- [x] Battery detection
- [x] CSV compatibility database
- [x] Basic compatibility engine
- [ ] GPU detection
- [ ] SSD and HDD detection
- [ ] RAM compatibility checking
- [ ] CPU compatibility checking
- [ ] Online hardware database
- [ ] Improved hardware identification
- [ ] Advanced compatibility validation
- [ ] Linux support
- [ ] Graphical user interface

## Contributing

Contributions, suggestions, and bug reports are welcome!

If you want to contribute:

1. Fork the repository.
2. Create a new branch.
3. Make your changes.
4. Test your implementation.
5. Submit a Pull Request.

## Disclaimer

This project is intended for educational and informational purposes.

Always verify hardware specifications and compatibility with the manufacturer's official documentation before purchasing or installing components.

## License

This project is licensed under the MIT License.

---

**Developed with C++**
