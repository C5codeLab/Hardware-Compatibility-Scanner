#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <windows.h>
#include <Wbemidl.h>
#include <comdef.h>

#pragma comment(lib, "wbemuuid.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")

using namespace std;

typedef map<string, string> WmiRow;

struct SystemInfo {
    string manufacturer, model, cpu, motherboard, bios;
    vector<WmiRow> memory, gpus, disks, batteries, network;
};

string lowerText(string s) {
    transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(tolower(c)); });
    return s;
}

string trimText(const string& s) {
    size_t first = s.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

string wideToUtf8(const wstring& value) {
    if (value.empty()) return "";
    int needed = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, NULL, 0, NULL, NULL);
    if (needed <= 1) return "";
    vector<char> buffer(needed);
    WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, &buffer[0], needed, NULL, NULL);
    return string(&buffer[0]);
}

string variantToString(VARIANT& value) {
    if (value.vt == VT_EMPTY || value.vt == VT_NULL) return "";
    VARIANT converted;
    VariantInit(&converted);
    string result;
    if (SUCCEEDED(VariantChangeType(&converted, &value, 0, VT_BSTR))) {
        if (converted.bstrVal) result = wideToUtf8(converted.bstrVal);
    }
    VariantClear(&converted);
    return result;
}

vector<WmiRow> queryWMI(
    IWbemServices* service,
    const wstring& query,
    const vector<wstring>& properties
) {
    vector<WmiRow> rows;
    if (!service) return rows;

    IEnumWbemClassObject* enumerator = NULL;
    HRESULT hr = service->ExecQuery(
        _bstr_t(L"WQL"),
        _bstr_t(query.c_str()),
        WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY,
        NULL,
        &enumerator
    );

    if (FAILED(hr) || !enumerator) return rows;

    IWbemClassObject* object = NULL;
    ULONG returned = 0;

    while (enumerator->Next(WBEM_INFINITE, 1, &object, &returned) == S_OK) {
        WmiRow row;

        for (size_t i = 0; i < properties.size(); ++i) {
            VARIANT value;
            VariantInit(&value);

            HRESULT getResult = object->Get(properties[i].c_str(), 0, &value, NULL, NULL);
            if (SUCCEEDED(getResult)) {
                row[wideToUtf8(properties[i])] = variantToString(value);
            } else {
                row[wideToUtf8(properties[i])] = "";
            }
            VariantClear(&value);
        }

        rows.push_back(row);
        object->Release();
        object = NULL;
    }

    enumerator->Release();
    return rows;
}

string firstValue(IWbemServices* service, const wstring& query, const wstring& property) {
    vector<wstring> props(1, property);
    vector<WmiRow> rows = queryWMI(service, query, props);
    if (rows.empty()) return "Unknown";
    string key = wideToUtf8(property);
    if (rows[0].find(key) == rows[0].end() || rows[0][key].empty()) return "Unknown";
    return rows[0][key];
}

string getField(const WmiRow& row, const string& key) {
    map<string, string>::const_iterator it = row.find(key);
    if (it == row.end() || it->second.empty()) return "Unknown";
    return it->second;
}

SystemInfo scanSystem(IWbemServices* service) {
    SystemInfo info;

    cout << "\n[+] Scanning computer...\n";
    info.manufacturer = firstValue(service, L"SELECT * FROM Win32_ComputerSystem", L"Manufacturer");
    info.model = firstValue(service, L"SELECT * FROM Win32_ComputerSystem", L"Model");
    info.cpu = firstValue(service, L"SELECT * FROM Win32_Processor", L"Name");
    info.motherboard = firstValue(service, L"SELECT * FROM Win32_BaseBoard", L"Product");
    info.bios = firstValue(service, L"SELECT * FROM Win32_BIOS", L"SMBIOSBIOSVersion");

    vector<wstring> memoryProps;
    memoryProps.push_back(L"DeviceLocator");
    memoryProps.push_back(L"Capacity");
    memoryProps.push_back(L"Manufacturer");
    memoryProps.push_back(L"PartNumber");
    memoryProps.push_back(L"Speed");
    memoryProps.push_back(L"ConfiguredClockSpeed");
    memoryProps.push_back(L"SMBIOSMemoryType");
    memoryProps.push_back(L"FormFactor");
    info.memory = queryWMI(service, L"SELECT * FROM Win32_PhysicalMemory", memoryProps);

    vector<wstring> gpuProps;
    gpuProps.push_back(L"Name");
    gpuProps.push_back(L"DriverVersion");
    gpuProps.push_back(L"VideoProcessor");
    gpuProps.push_back(L"AdapterRAM");
    info.gpus = queryWMI(service, L"SELECT * FROM Win32_VideoController", gpuProps);

    vector<wstring> diskProps;
    diskProps.push_back(L"Model");
    diskProps.push_back(L"InterfaceType");
    diskProps.push_back(L"MediaType");
    diskProps.push_back(L"Size");
    diskProps.push_back(L"PNPDeviceID");
    info.disks = queryWMI(service, L"SELECT * FROM Win32_DiskDrive", diskProps);

    vector<wstring> batteryProps;
    batteryProps.push_back(L"Name");
    batteryProps.push_back(L"Chemistry");
    batteryProps.push_back(L"DesignVoltage");
    batteryProps.push_back(L"Status");
    info.batteries = queryWMI(service, L"SELECT * FROM Win32_Battery", batteryProps);

    vector<wstring> netProps;
    netProps.push_back(L"Name");
    netProps.push_back(L"AdapterType");
    netProps.push_back(L"Speed");
    netProps.push_back(L"MACAddress");
    info.network = queryWMI(service,
        L"SELECT * FROM Win32_NetworkAdapter WHERE PhysicalAdapter = TRUE", netProps);

    cout << "[+] Scan completed.\n";
    return info;
}

string bytesToGB(const string& value) {
    if (value.empty()) return "Unknown";
    try {
        unsigned long long bytes = strtoull(value.c_str(), NULL, 10);
        ostringstream out;
        out.setf(ios::fixed);
        out.precision(2);
        out << (static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0)) << " GB";
        return out.str();
    } catch (...) {
        return "Unknown";
    }
}

string memoryTypeName(const string& code) {
    // SMBIOS memory type values commonly reported by Windows.
    if (code == "20") return "DDR";
    if (code == "21") return "DDR2";
    if (code == "24") return "DDR3";
    if (code == "26") return "DDR4";
    if (code == "34") return "DDR5";
    return "Unknown (SMBIOS code " + (code.empty() ? "?" : code) + ")";
}

void printSection(const string& title, const vector<WmiRow>& rows,
                  const vector<string>& fields) {
    cout << "\n--- " << title << " ---\n";
    if (rows.empty()) {
        cout << "No information returned by WMI.\n";
        return;
    }

    for (size_t i = 0; i < rows.size(); ++i) {
        cout << "[" << (i + 1) << "]\n";
        for (size_t j = 0; j < fields.size(); ++j) {
            cout << "  " << fields[j] << ": " << getField(rows[i], fields[j]) << "\n";
        }
    }
}

void showSystemInfo(const SystemInfo& info) {
    cout << "\n========== SYSTEM SUMMARY ==========\n";
    cout << "Manufacturer : " << info.manufacturer << "\n";
    cout << "Model        : " << info.model << "\n";
    cout << "CPU          : " << info.cpu << "\n";
    cout << "Motherboard  : " << info.motherboard << "\n";
    cout << "BIOS         : " << info.bios << "\n";

    cout << "\n--- RAM MODULES ---\n";
    if (info.memory.empty()) cout << "No RAM information returned by WMI.\n";
    for (size_t i = 0; i < info.memory.size(); ++i) {
        const WmiRow& r = info.memory[i];
        cout << "[" << (i + 1) << "] "
             << getField(r, "DeviceLocator")
             << " | " << bytesToGB(getField(r, "Capacity"))
             << " | " << getField(r, "Manufacturer")
             << " | Part: " << getField(r, "PartNumber")
             << " | Speed: " << getField(r, "Speed") << " MT/s"
             << " | Configured: " << getField(r, "ConfiguredClockSpeed") << " MT/s"
             << " | Type: " << memoryTypeName(getField(r, "SMBIOSMemoryType"))
             << " | FormFactor code: " << getField(r, "FormFactor") << "\n";
    }

    printSection("GRAPHICS / GPU", info.gpus,
        vector<string>{"Name", "VideoProcessor", "DriverVersion", "AdapterRAM"});
    printSection("STORAGE", info.disks,
        vector<string>{"Model", "InterfaceType", "MediaType", "Size", "PNPDeviceID"});
    printSection("BATTERIES", info.batteries,
        vector<string>{"Name", "Chemistry", "DesignVoltage", "Status"});
    printSection("NETWORK ADAPTERS", info.network,
        vector<string>{"Name", "AdapterType", "Speed", "MACAddress"});

    cout << "\n====================================\n";
}

string canonicalComponent(string value) {
    value = lowerText(trimText(value));
    if (value == "1" || value == "ram" || value == "memory") return "ram";
    if (value == "2" || value == "cpu" || value == "processor") return "cpu";
    if (value == "3" || value == "gpu" || value == "graphics" || value == "vga") return "gpu";
    if (value == "4" || value == "storage" || value == "ssd" || value == "hdd" || value == "disk") return "storage";
    if (value == "5" || value == "battery") return "battery";
    if (value == "6" || value == "motherboard" || value == "mainboard") return "motherboard";
    if (value == "7" || value == "network" || value == "wifi" || value == "ethernet") return "network";
    return "";
}

bool checkDatabase(const string& component, const string& hostModel,
                  const string& candidate, bool& found, string& notes) {
    ifstream file("compatibility.csv");
    found = false;
    notes = "";

    if (!file.is_open()) {
        cout << "\n[!] compatibility.csv was not found in the program working directory.\n";
        return false;
    }

    string line;
    getline(file, line); // header

    while (getline(file, line)) {
        stringstream ss(line);
        string dbComponent, dbHost, dbCandidate, dbCompatible, dbNotes;

        if (!getline(ss, dbComponent, ',')) continue;
        if (!getline(ss, dbHost, ',')) continue;
        if (!getline(ss, dbCandidate, ',')) continue;
        if (!getline(ss, dbCompatible, ',')) continue;
        getline(ss, dbNotes);

        if (lowerText(trimText(dbComponent)) == lowerText(component) &&
            lowerText(trimText(dbHost)) == lowerText(hostModel) &&
            lowerText(trimText(dbCandidate)) == lowerText(candidate)) {
            found = true;
            notes = trimText(dbNotes);
            file.close();
            return lowerText(trimText(dbCompatible)) == "true";
        }
    }

    file.close();
    return false;
}

void runCompatibilityCheck(const SystemInfo& info) {
    cout << "\nWhat component do you want to check?\n"
         << "1. RAM\n2. CPU\n3. GPU\n4. Storage (SSD/HDD)\n"
         << "5. Battery\n6. Motherboard\n7. Network adapter\n"
         << "0. Back / Exit\n\nSelect: ";

    string choice;
    getline(cin, choice);
    if (choice == "0") return;

    string component = canonicalComponent(choice);
    if (component.empty()) {
        cout << "[!] Invalid component selection.\n";
        return;
    }

    cout << "Enter the exact model / part number you want to check:\n> ";
    string candidate;
    getline(cin, candidate);
    candidate = trimText(candidate);

    if (candidate.empty()) {
        cout << "[!] Candidate cannot be empty.\n";
        return;
    }

    bool found = false;
    string notes;
    bool compatible = checkDatabase(component, info.model, candidate, found, notes);

    cout << "\n========== COMPATIBILITY RESULT ==========\n";
    if (!found) {
        cout << "RESULT: UNKNOWN\n";
        cout << "No exact record was found in compatibility.csv.\n";
        cout << "Add a verified record before treating this part as compatible.\n";
    } else if (compatible) {
        cout << "RESULT: TRUE (DATABASE MATCH)\n";
        cout << "The database marks this part as compatible.\n";
    } else {
        cout << "RESULT: FALSE (DATABASE MATCH)\n";
        cout << "The database marks this part as incompatible.\n";
    }
    if (!notes.empty()) cout << "Notes: " << notes << "\n";
    cout << "==========================================\n";
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    cout << "============================================\n";
    cout << "   HARDWARE COMPATIBILITY SCANNER v2.0\n";
    cout << "============================================\n";

    HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(hr)) {
        cout << "[!] COM initialization failed. HRESULT: " << hr << "\n";
        return 1;
    }

    hr = CoInitializeSecurity(NULL, -1, NULL, NULL,
        RPC_C_AUTHN_LEVEL_DEFAULT, RPC_C_IMP_LEVEL_IMPERSONATE,
        NULL, EOAC_NONE, NULL);

    // RPC_E_TOO_LATE means security was already initialized by this process.
    if (FAILED(hr) && hr != RPC_E_TOO_LATE) {
        cout << "[!] WMI security initialization failed. HRESULT: " << hr << "\n";
        CoUninitialize();
        return 1;
    }

    IWbemLocator* locator = NULL;
    hr = CoCreateInstance(CLSID_WbemLocator, NULL, CLSCTX_INPROC_SERVER,
        IID_IWbemLocator, reinterpret_cast<void**>(&locator));

    if (FAILED(hr) || !locator) {
        cout << "[!] Could not create WMI locator.\n";
        CoUninitialize();
        return 1;
    }

    IWbemServices* service = NULL;
    hr = locator->ConnectServer(_bstr_t(L"ROOT\\CIMV2"),
        NULL, NULL, NULL, 0, NULL, NULL, &service);

    if (FAILED(hr) || !service) {
        cout << "[!] Could not connect to WMI.\n";
        locator->Release();
        CoUninitialize();
        return 1;
    }

    hr = CoSetProxyBlanket(service, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE,
        NULL, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE,
        NULL, EOAC_NONE);

    if (FAILED(hr)) {
        cout << "[!] Could not configure WMI security.\n";
        service->Release();
        locator->Release();
        CoUninitialize();
        return 1;
    }

    SystemInfo system = scanSystem(service);
    showSystemInfo(system);

    bool running = true;
    while (running) {
        cout << "\n1. Check a component\n0. Exit\nSelect: ";
        string menu;
        getline(cin, menu);
        if (menu == "0") running = false;
        else if (menu == "1") runCompatibilityCheck(system);
        else cout << "[!] Invalid option.\n";
    }

    service->Release();
    locator->Release();
    CoUninitialize();

    cout << "\n[+] Program terminated.\n";
    return 0;
}
