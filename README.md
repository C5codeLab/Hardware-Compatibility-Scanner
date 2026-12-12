# Hardware Compatibility Scanner

A C++ hardware detection and battery compatibility checking tool for Windows.

## About

Hardware Compatibility Scanner is a command-line application developed in C++ that collects hardware information from a Windows computer and checks battery compatibility using a local CSV database.

The project uses Windows Management Instrumentation (WMI) to retrieve system specifications and provides a simple terminal interface for compatibility checks.

## Features

- Automatic hardware information scanning.
- Computer manufacturer detection.
- Computer model detection.
- CPU identification.
- Motherboard identification.
- BIOS information retrieval.
- Installed RAM capacity calculation.
- Battery information detection.
- Local CSV compatibility database.
- Case-insensitive model matching.
- Terminal-based interface.
- TRUE, FALSE, and UNKNOWN results.

## Technologies

- C++
- Windows API
- Windows Management Instrumentation (WMI)
- COM (Component Object Model)
- STL
- CSV

## Requirements

- Windows 10 or Windows 11.
- Dev-C++ or another compatible C++ IDE.
- MinGW GCC compiler with C++11 support.
- Windows WMI services.

## Project Structure

```text
Hardware-Compatibility-Scanner/
│
├── hardware.cpp
├── compatibility.csv
├── README.md
├── LICENSE
├── CHANGELOG.md
└── .gitignore
```

## Installation

### 1. Clone the repository

```bash
git clone https://github.com/YOUR_USERNAME/Hardware-Compatibility-Scanner.git
```

### 2. Open the project

Open `hardware.cpp` using Dev-C++ or another compatible C++ IDE.

### 3. Configure the compiler

Make sure C++11 or newer is enabled.

For GCC, use:

```bash
-std=c++11
```

Required Windows libraries:

```bash
-lole32 -loleaut32 -luuid -lwbemuuid
```

### 4. Run the application

Compile and execute the project.

Make sure `compatibility.csv` is located in the application's working directory.

## Compatibility Database

The application uses a local CSV file named `compatibility.csv`.

Example:

```csv
LaptopModel,BatteryModel,Compatible
LENOVO IDEAPAD EXAMPLE,L17M3P52,true
LENOVO IDEAPAD EXAMPLE,BATTERY-EXAMPLE-02,false
```

### Database Fields

| Field | Description |
|---|---|
| LaptopModel | Computer model |
| BatteryModel | Battery model |
| Compatible | Compatibility status |

The example records are placeholders. Real compatibility information must be verified before being added.

## Compatibility Results

| Result | Description |
|---|---|
| TRUE | A matching compatible record was found. |
| FALSE | A matching incompatible record was found. |
| UNKNOWN | No matching record was found. |

UNKNOWN does not mean that a component is incompatible. It means that the database does not contain a matching record.

## How It Works

1. The application initializes the Windows COM environment.
2. It connects to Windows Management Instrumentation.
3. It retrieves hardware information.
4. It displays the detected system specifications.
5. The user selects the Battery option.
6. The user enters a battery model.
7. The application searches the local CSV database.
8. The compatibility result is displayed.

## Current Limitations

- Windows-only implementation.
- Battery compatibility checking is currently supported.
- Compatibility checks depend on manually maintained CSV records.
- Exact model matching is used.
- WMI may not report complete battery information on every device.
- Physical dimensions, voltage, connector types, and electrical specifications are not independently validated.

A TRUE result represents a database match, not an independent hardware certification.

## Roadmap

- [x] Windows hardware detection
- [x] CPU identification
- [x] RAM detection
- [x] Motherboard identification
- [x] BIOS detection
- [x] Battery detection
- [x] Local CSV database
- [x] Basic battery compatibility checking
- [ ] GPU detection
- [ ] SSD and HDD detection
- [ ] RAM compatibility checking
- [ ] CPU compatibility checking
- [ ] Improved hardware identification
- [ ] Online compatibility database
- [ ] Linux support
- [ ] Graphical user interface

## Privacy

Hardware information is collected locally through Windows WMI.

The current implementation does not intentionally transmit hardware information to external servers.

## Contributing

Contributions, suggestions, and bug reports are welcome.

1. Fork the repository.
2. Create a new branch.
3. Make your changes.
4. Test your code.
5. Submit a Pull Request.

## Disclaimer

This project is intended for educational and informational purposes.

Always verify hardware compatibility using official manufacturer documentation before purchasing or installing components.

## License

This project is licensed under the MIT License.

---

Developed with C++.
