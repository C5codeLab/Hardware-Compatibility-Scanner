// ============================================================
// Hardware Compatibility Scanner v2.1
// Windows WMI-based hardware scanner + compatibility checker
// Compiler: Dev-C++ / MinGW, C++11
// Linker:   -lole32 -loleaut32 -luuid -lwbemuuid
// ============================================================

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

using namespace std;

// ------------------------------------------------------------
// CONFIGURATION
// ------------------------------------------------------------
#define APP_VERSION        "2.1"
#define RAM_PROFILE_MODEL  "20354"

#ifdef _MSC_VER
#pragma comment(lib, "wbemuuid.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")
#endif

// ------------------------------------------------------------
// TYPES
// ------------------------------------------------------------
typedef map<string, string> WmiRow;

enum CompatResult {
    RESULT_UNKNOWN = 0,
    RESULT_TRUE    = 1,
    RESULT_FALSE   = 2
};

struct SystemInfo {
    string manufacturer;
    string model;
    string cpu;
    string motherboard;
    string bios;

    vector<WmiRow> memory;
    vector<WmiRow> gpus;
    vector<WmiRow> disks;
    vector<WmiRow> batteries;
    vector<WmiRow> network;
};

// ------------------------------------------------------------
// STRING UTILITIES
// ------------------------------------------------------------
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

string compactText(string s) {
    s = lowerText(s);
    s.erase(remove_if(s.begin(), s.end(),
        [](unsigned char c) { return isspace(c); }), s.end());
    return s;
}

bool isUnknown(const string& s) {
    return s.empty()
        || lowerText(s) == "unknown"
        || lowerText(s) == "n/a";
}

bool containsText(const string& source, const string& value) {
    return lowerText(source).find(lowerText(value)) != string::npos;
}

bool modelMatches(const string& hostModel, const string& profile) {
    return containsText(hostModel, profile);
}

bool hostModelMatches(const string& dbHost, const string& hostModel) {
    return containsText(dbHost, hostModel)
        || containsText(hostModel, dbHost);
}

// ------------------------------------------------------------
// SAFE INPUT
// ------------------------------------------------------------
bool readInput(const string& prompt, string& result) {
    cout << prompt;
    if (!getline(cin, result)) return false;

    result = trimText(result);

    if (result.length() > 256) {
        cout << "[!] Input is too long. Maximum 256 characters.\n";
        result = "";
        return true;
    }
    return true;
}

// ------------------------------------------------------------
// WINDOWS / WMI UTILITIES
// ------------------------------------------------------------
string wideToUtf8(const wstring& value) {
    if (value.empty()) return "";

    int needed = WideCharToMultiByte(CP_UTF8, 0,
        value.c_str(), -1, NULL, 0, NULL, NULL);
    if (needed <= 1) return "";

    vector<char> buffer(needed);
    WideCharToMultiByte(CP_UTF8, 0,
        value.c_str(), -1, &buffer[0], needed, NULL, NULL);

    return string(&buffer[0]);
}

string variantToString(VARIANT& value) {
    if (value.vt == VT_EMPTY || value.vt == VT_NULL) return "";

    VARIANT converted;
    VariantInit(&converted);

    string result;
    if (SUCCEEDED(VariantChangeType(&converted, &value, 0, VT_BSTR))) {
        if (converted.bstrVal)
            result = wideToUtf8(converted.bstrVal);
    }

    VariantClear(&converted);
    return result;
}

string getField(const WmiRow& row, const string& key) {
    map<string, string>::const_iterator it = row.find(key);
    if (it == row.end() || it->second.empty()) return "Unknown";
    return it->second;
}

// ------------------------------------------------------------
// WMI QUERY ENGINE
// ------------------------------------------------------------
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

            HRESULT res = object->Get(
                properties[i].c_str(), 0, &value, NULL, NULL);

            string key = wideToUtf8(properties[i]);

            if (SUCCEEDED(res))
                row[key] = variantToString(value);
            else
                row[key] = "";

            VariantClear(&value);
        }

        rows.push_back(row);
        object->Release();
        object = NULL;
    }

    enumerator->Release();
    return rows;
}

string firstValue(
    IWbemServices* service,
    const wstring& query,
    const wstring& property
) {
    vector<wstring> props(1, property);
    vector<WmiRow> rows = queryWMI(service, query, props);

    if (rows.empty()) return "Unknown";

    string key = wideToUtf8(property);
    if (rows[0].find(key) == rows[0].end()) return "Unknown";
    if (rows[0][key].empty()) return "Unknown";

    return rows[0][key];
}

// ------------------------------------------------------------
// HARDWARE SCANNER
// ------------------------------------------------------------
SystemInfo scanSystem(IWbemServices* service) {
    SystemInfo info;

    cout << "\n[+] Scanning hardware...\n";

    info.manufacturer = firstValue(service,
        L"SELECT * FROM Win32_ComputerSystem", L"Manufacturer");
    info.model        = firstValue(service,
        L"SELECT * FROM Win32_ComputerSystem", L"Model");
    info.cpu          = firstValue(service,
        L"SELECT * FROM Win32_Processor", L"Name");
    info.motherboard  = firstValue(service,
        L"SELECT * FROM Win32_BaseBoard", L"Product");
    info.bios         = firstValue(service,
        L"SELECT * FROM Win32_BIOS", L"SMBIOSBIOSVersion");

    // RAM
    vector<wstring> memProps;
    memProps.push_back(L"DeviceLocator");
    memProps.push_back(L"Capacity");
    memProps.push_back(L"Manufacturer");
    memProps.push_back(L"PartNumber");
    memProps.push_back(L"Speed");
    memProps.push_back(L"ConfiguredClockSpeed");
    memProps.push_back(L"SMBIOSMemoryType");
    memProps.push_back(L"FormFactor");
    info.memory = queryWMI(service,
        L"SELECT * FROM Win32_PhysicalMemory", memProps);

    // GPU
    vector<wstring> gpuProps;
    gpuProps.push_back(L"Name");
    gpuProps.push_back(L"DriverVersion");
    gpuProps.push_back(L"VideoProcessor");
    gpuProps.push_back(L"AdapterRAM");
    info.gpus = queryWMI(service,
        L"SELECT * FROM Win32_VideoController", gpuProps);

    // Storage
    vector<wstring> diskProps;
    diskProps.push_back(L"Model");
    diskProps.push_back(L"InterfaceType");
    diskProps.push_back(L"MediaType");
    diskProps.push_back(L"Size");
    diskProps.push_back(L"PNPDeviceID");
    info.disks = queryWMI(service,
        L"SELECT * FROM Win32_DiskDrive", diskProps);

    // Battery
    vector<wstring> batProps;
    batProps.push_back(L"Name");
    batProps.push_back(L"Chemistry");
    batProps.push_back(L"DesignVoltage");
    batProps.push_back(L"Status");
    info.batteries = queryWMI(service,
        L"SELECT * FROM Win32_Battery", batProps);

    // Network
    vector<wstring> netProps;
    netProps.push_back(L"Name");
    netProps.push_back(L"AdapterType");
    netProps.push_back(L"Speed");
    netProps.push_back(L"MACAddress");
    info.network = queryWMI(service,
        L"SELECT * FROM Win32_NetworkAdapter WHERE PhysicalAdapter = TRUE",
        netProps);

    cout << "[+] Scan completed.\n";
    return info;
}

// ------------------------------------------------------------
// HARDWARE VALUE HELPERS
// ------------------------------------------------------------
string bytesToGB(const string& value) {
    if (isUnknown(value)) return "Unknown";

    char* end = NULL;
    unsigned long long bytes = strtoull(value.c_str(), &end, 10);

    if (end == value.c_str() || *end != '\0') return "Unknown";
    if (bytes == 0) return "Unknown";

    ostringstream out;
    out.setf(ios::fixed);
    out.precision(2);
    out << (static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0));
    return out.str() + " GB";
}

string memoryTypeName(const string& code) {
    if (code.empty())  return "Unknown";
    if (code == "19")  return "DDR";          // 0x13
    if (code == "20")  return "DDR2";         // 0x14
    if (code == "21")  return "DDR2 FB-DIMM"; // 0x15
    if (code == "24")  return "DDR3";         // 0x18
    if (code == "26")  return "DDR4";         // 0x1A
    if (code == "34")  return "DDR5";         // 0x22
    return "Unknown (code " + code + ")";
}

string formFactorName(const string& code) {
    if (code.empty()) return "Unknown";
    if (code == "0")  return "Unknown";
    if (code == "1")  return "Other";
    if (code == "7")  return "SIMM";
    if (code == "8")  return "DIMM";
    if (code == "12") return "SODIMM";
    if (code == "13") return "SRIMM";
    if (code == "23") return "LGA";
    return "Unknown (code " + code + ")";
}

string adapterMemory(const string& value) {
    if (isUnknown(value)) return "Unknown";

    char* end = NULL;
    long long amount = strtoll(value.c_str(), &end, 10);

    if (end == value.c_str() || *end != '\0') return "Unknown";
    if (amount <= 0) return "Unknown";

    return bytesToGB(value);
}

string networkSpeed(const string& value) {
    if (isUnknown(value)) return "Unknown";

    char* end = NULL;
    unsigned long long speed = strtoull(value.c_str(), &end, 10);

    if (end == value.c_str() || *end != '\0') return "Unknown";
    if (speed == 0 || speed > 100000000000ULL) return "Unknown";

    ostringstream out;
    out << (speed / 1000000ULL) << " Mbps";
    return out.str();
}

// ------------------------------------------------------------
// TOTAL RAM
// ------------------------------------------------------------
unsigned long long getTotalRAM(const vector<WmiRow>& memory) {
    unsigned long long total = 0;

    for (size_t i = 0; i < memory.size(); ++i) {
        string value = getField(memory[i], "Capacity");
        if (isUnknown(value)) continue;

        char* end = NULL;
        unsigned long long bytes = strtoull(value.c_str(), &end, 10);
        if (end != value.c_str() && *end == '\0')
            total += bytes;
    }
    return total;
}

// ------------------------------------------------------------
// DISPLAY HELPERS
// ------------------------------------------------------------
void printSection(
    const string& title,
    const vector<WmiRow>& rows,
    const vector<string>& fields
) {
    cout << "\n--- " << title << " ---\n";

    if (rows.empty()) {
        cout << "No information returned by WMI.\n";
        return;
    }

    for (size_t i = 0; i < rows.size(); ++i) {
        cout << "\n[" << (i + 1) << "]\n";

        for (size_t j = 0; j < fields.size(); ++j) {
            string value = getField(rows[i], fields[j]);

            if (fields[j] == "AdapterRAM")
                value = adapterMemory(value);
            else if (fields[j] == "Speed" && title == "NETWORK ADAPTERS")
                value = networkSpeed(value);
            else if (fields[j] == "Size")
                value = bytesToGB(value);
            else if (fields[j] == "SMBIOSMemoryType")
                value = memoryTypeName(value);
            else if (fields[j] == "FormFactor")
                value = formFactorName(value);

            cout << "  " << fields[j] << ": " << value << "\n";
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

    if (info.memory.empty()) {
        cout << "No RAM information returned by WMI.\n";
    }

    for (size_t i = 0; i < info.memory.size(); ++i) {
        const WmiRow& r = info.memory[i];

        cout << "\n[" << (i + 1) << "] ";
        cout << getField(r, "DeviceLocator");
        cout << " | " << bytesToGB(getField(r, "Capacity"));
        cout << " | " << getField(r, "Manufacturer");
        cout << " | Part: " << getField(r, "PartNumber");
        cout << " | Speed: " << getField(r, "Speed") << " MT/s";
        cout << " | Configured: " << getField(r, "ConfiguredClockSpeed") << " MT/s";
        cout << " | Type: " << memoryTypeName(getField(r, "SMBIOSMemoryType"));
        cout << " | Form: " << formFactorName(getField(r, "FormFactor"));
        cout << "\n";
    }

    unsigned long long total = getTotalRAM(info.memory);
    if (total > 0) {
        ostringstream totalText;
        totalText << total;
        cout << "\nTotal Installed RAM: " << bytesToGB(totalText.str()) << "\n";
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

// ------------------------------------------------------------
// COMPONENT IDENTIFICATION
// ------------------------------------------------------------
string canonicalComponent(string value) {
    value = lowerText(trimText(value));

    if (value == "1" || value == "ram" || value == "memory")       return "ram";
    if (value == "2" || value == "cpu" || value == "processor")    return "cpu";
    if (value == "3" || value == "gpu" || value == "graphics"
        || value == "vga")                                          return "gpu";
    if (value == "4" || value == "storage" || value == "ssd"
        || value == "hdd" || value == "disk")                       return "storage";
    if (value == "5" || value == "battery")                        return "battery";
    if (value == "6" || value == "motherboard"
        || value == "mainboard")                                    return "motherboard";
    if (value == "7" || value == "network"
        || value == "wifi" || value == "ethernet")                  return "network";
    return "";
}

string componentDisplayName(const string& component) {
    if (component == "ram")         return "RAM";
    if (component == "cpu")         return "CPU";
    if (component == "gpu")         return "GPU";
    if (component == "storage")     return "Storage";
    if (component == "battery")     return "Battery";
    if (component == "motherboard") return "Motherboard";
    if (component == "network")     return "Network Adapter";
    return component;
}

// ------------------------------------------------------------
// CSV COMPATIBILITY DATABASE
// Format: Component,ComputerModel,CandidateModel,Compatible,Notes
// ------------------------------------------------------------
bool checkDatabase(
    const string& component,
    const string& hostModel,
    const string& candidate,
    bool& found,
    string& notes
) {
    found = false;
    notes = "";

    ifstream file("compatibility.csv");
    if (!file.is_open()) {
        cout << "\n[!] compatibility.csv not found in working directory.\n";
        return false;
    }

    string rawLine;
    getline(file, rawLine); // skip header

    while (getline(file, rawLine)) {
        if (rawLine.length() > 4096) continue;

        string line = trimText(rawLine);
        if (line.empty() || line[0] == '#') continue;

        stringstream ss(line);

        string dbComponent, dbHost, dbCandidate, dbCompatible, dbNotes;
        if (!getline(ss, dbComponent, ',')) continue;
        if (!getline(ss, dbHost, ','))      continue;
        if (!getline(ss, dbCandidate, ',')) continue;
        if (!getline(ss, dbCompatible, ',')) continue;
        getline(ss, dbNotes);

        if (lowerText(trimText(dbComponent)) != lowerText(component)) continue;
        if (!hostModelMatches(trimText(dbHost), hostModel))           continue;
        if (lowerText(trimText(dbCandidate))
            != lowerText(trimText(candidate)))                         continue;

        found = true;
        notes = trimText(dbNotes);
        file.close();
        return lowerText(trimText(dbCompatible)) == "true";
    }

    file.close();
    return false;
}

// ------------------------------------------------------------
// RAM SPECIFICATION ENGINE (Lenovo 20354 profile)
// ------------------------------------------------------------
int extractNumberBefore(const string& text, const string& marker) {
    size_t pos = text.find(marker);
    if (pos == string::npos || pos == 0) return -1;

    size_t start = pos;
    while (start > 0 && isdigit((unsigned char)text[start - 1]))
        --start;

    if (start == pos) return -1;
    return atoi(text.substr(start, pos - start).c_str());
}

int extractModuleCount(const string& text) {
    size_t gb = text.find("gb");
    if (gb == string::npos) return 1;

    size_t x = text.rfind('x', gb);
    if (x == string::npos || x == 0) return 1;

    size_t start = x;
    while (start > 0 && isdigit((unsigned char)text[start - 1]))
        --start;

    if (start == x) return 1;
    return atoi(text.substr(start, x - start).c_str());
}

CompatResult evaluateRamProfile(
    const string& hostModel,
    const string& candidate,
    string& summary
) {
    summary = "";
    string s = compactText(candidate);

    if (!modelMatches(hostModel, RAM_PROFILE_MODEL)) {
        summary = "No automatic RAM profile exists for this model.";
        return RESULT_UNKNOWN;
    }

    if (s.find("ddr3l") == string::npos) {
        summary =
            "DDR3L must be explicitly specified.\n"
            "WMI cannot reliably distinguish DDR3 from DDR3L.";
        return RESULT_UNKNOWN;
    }

    if (s.find("so-dimm") == string::npos && s.find("sodimm") == string::npos) {
        summary = "SO-DIMM form factor must be specified.";
        return RESULT_UNKNOWN;
    }

    if (s.find("1600") == string::npos) {
        summary = "This profile requires DDR3L-1600. Specify 1600 in the input.";
        return RESULT_UNKNOWN;
    }

    int capacity = extractNumberBefore(s, "gb");
    if (capacity <= 0) {
        summary = "RAM capacity could not be detected. Example: 2x8GB";
        return RESULT_UNKNOWN;
    }

    int modules = extractModuleCount(s);
    if (modules < 1) {
        summary = "Invalid module count.";
        return RESULT_UNKNOWN;
    }

    int total = capacity * modules;

    if (modules > 2) {
        summary = "Maximum supported modules for this profile: 2";
        return RESULT_FALSE;
    }
    if (capacity > 8) {
        summary = "Maximum capacity per module: 8GB";
        return RESULT_FALSE;
    }
    if (total > 16) {
        summary = "Maximum total RAM capacity: 16GB";
        return RESULT_FALSE;
    }

    ostringstream out;
    out << "RAM Type       : DDR3L\n";
    out << "Form Factor    : SO-DIMM\n";
    out << "Frequency      : 1600 MT/s\n";
    out << "Module Count   : " << modules << "\n";
    out << "Per Module     : " << capacity << "GB\n";
    out << "Total Capacity : " << total << "GB\n";
    out << "\n[!] Verify the exact RAM part number before purchase.";
    summary = out.str();

    return RESULT_TRUE;
}

// ------------------------------------------------------------
// COMPATIBILITY MENU
// ------------------------------------------------------------
void handleRAMCheck(const SystemInfo& info) {
    cout << "\nComputer model: " << info.model << "\n";
    cout << "Example: Samsung DDR3L 2x8GB 1600 SO-DIMM\n";

    string candidate;
    if (!readInput("\nEnter RAM specifications:\n> ", candidate)) return;

    if (candidate.empty()) {
        cout << "[!] RAM description cannot be empty.\n";
        return;
    }

    string autoSummary;
    CompatResult autoResult =
        evaluateRamProfile(info.model, candidate, autoSummary);

    if (autoResult == RESULT_TRUE || autoResult == RESULT_FALSE) {
        cout << "\n========== RAM RESULT ==========\n";
        if (autoResult == RESULT_TRUE)
            cout << "RESULT: TRUE (SPECIFICATION MATCH)\n";
        else
            cout << "RESULT: FALSE (SPECIFICATION MISMATCH)\n";
        cout << autoSummary << "\n";
        cout << "================================\n";
        return;
    }

    // Auto check inconclusive -> try CSV fallback
    bool found = false;
    string notes;
    bool compat = checkDatabase("ram", info.model, candidate, found, notes);

    if (found) {
        cout << "\n========== RAM RESULT (CSV) ==========\n";
        cout << (compat
            ? "RESULT: TRUE (DATABASE MATCH)\n"
            : "RESULT: FALSE (DATABASE MATCH)\n");
        if (!notes.empty()) cout << "Notes: " << notes << "\n";
        cout << "======================================\n";
        return;
    }

    cout << "\n========== RAM RESULT ==========\n";
    cout << "RESULT: UNKNOWN\n";
    if (!autoSummary.empty()) cout << autoSummary << "\n";
    cout << "No matching record in compatibility.csv.\n";
    cout << "================================\n";
}

void handleGenericCheck(const SystemInfo& info, const string& component) {
    cout << "\nChecking " << componentDisplayName(component)
         << " for model " << info.model << "\n";

    string candidate;
    if (!readInput("\nEnter exact model / part number:\n> ", candidate))
        return;

    if (candidate.empty()) {
        cout << "[!] Candidate cannot be empty.\n";
        return;
    }

    bool found = false;
    string notes;
    bool compat = checkDatabase(
        component, info.model, candidate, found, notes);

    cout << "\n========== " << componentDisplayName(component)
         << " RESULT ==========\n";

    if (!found) {
        cout << "RESULT: UNKNOWN\n";
        cout << "No exact record was found in compatibility.csv.\n";
    } else if (compat) {
        cout << "RESULT: TRUE (DATABASE MATCH)\n";
        cout << "The database marks this part as compatible.\n";
    } else {
        cout << "RESULT: FALSE (DATABASE MATCH)\n";
        cout << "The database marks this part as incompatible.\n";
    }

    if (!notes.empty()) cout << "Notes: " << notes << "\n";
    cout << "===============================================\n";
}

void runCompatibilityCheck(const SystemInfo& info) {
    cout << "\n========== COMPATIBILITY CHECK ==========\n";
    cout << "1. RAM\n";
    cout << "2. CPU\n";
    cout << "3. GPU\n";
    cout << "4. Storage (SSD/HDD)\n";
    cout << "5. Battery\n";
    cout << "6. Motherboard\n";
    cout << "7. Network adapter\n";
    cout << "0. Back\n";

    string choice;
    if (!readInput("\nSelect: ", choice)) return;
    if (choice == "0") return;

    string component = canonicalComponent(choice);
    if (component.empty()) {
        cout << "[!] Invalid selection. Choose 0 to 7.\n";
        return;
    }

    if (component == "ram")
        handleRAMCheck(info);
    else
        handleGenericCheck(info, component);
}

// ------------------------------------------------------------
// MAIN
// ------------------------------------------------------------
int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    cout << "============================================\n";
    cout << "   HARDWARE COMPATIBILITY SCANNER v" << APP_VERSION << "\n";
    cout << "============================================\n";

    HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(hr)) {
        cout << "[!] COM initialization failed. HRESULT: " << hr << "\n";
        return 1;
    }

    hr = CoInitializeSecurity(
        NULL, -1, NULL, NULL,
        RPC_C_AUTHN_LEVEL_DEFAULT,
        RPC_C_IMP_LEVEL_IMPERSONATE,
        NULL, EOAC_NONE, NULL);

    if (FAILED(hr) && hr != RPC_E_TOO_LATE) {
        cout << "[!] WMI security initialization failed.\n";
        CoUninitialize();
        return 1;
    }

    IWbemLocator* locator = NULL;
    hr = CoCreateInstance(
        CLSID_WbemLocator, NULL,
        CLSCTX_INPROC_SERVER, IID_IWbemLocator,
        reinterpret_cast<void**>(&locator));

    if (FAILED(hr) || !locator) {
        cout << "[!] Could not create WMI locator.\n";
        CoUninitialize();
        return 1;
    }

    IWbemServices* service = NULL;
    hr = locator->ConnectServer(
        _bstr_t(L"ROOT\\CIMV2"),
        NULL, NULL, NULL, 0, NULL, NULL, &service);

    if (FAILED(hr) || !service) {
        cout << "[!] Could not connect to WMI.\n";
        locator->Release();
        CoUninitialize();
        return 1;
    }

    hr = CoSetProxyBlanket(
        service,
        RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE,
        NULL,
        RPC_C_AUTHN_LEVEL_CALL,
        RPC_C_IMP_LEVEL_IMPERSONATE,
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
        cout << "\n========== MAIN MENU ==========\n";
        cout << "1. Check component compatibility\n";
        cout << "2. Show hardware information again\n";
        cout << "0. Exit\n";

        string menu;
        if (!readInput("\nSelect: ", menu)) break;

        if (menu == "0")          running = false;
        else if (menu == "1")     runCompatibilityCheck(system);
        else if (menu == "2")     showSystemInfo(system);
        else cout << "[!] Invalid option. Enter 0, 1 or 2.\n";
    }

    service->Release();
    locator->Release();
    CoUninitialize();

    cout << "\n[+] Program terminated.\n";
    return 0;
}
