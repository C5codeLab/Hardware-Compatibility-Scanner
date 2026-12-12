#pragma comment(lib, "wbemuuid.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")
#pragma comment(lib, "comsuppw.lib")

#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <windows.h>
#include <Wbemidl.h>
#include <comdef.h>

#pragma comment(lib, "wbemuuid.lib")

using namespace std;

// ==========================================
// SYSTEM INFORMATION
// ==========================================

struct SystemInfo {
    string manufacturer;
    string model;
    string cpu;
    string motherboard;
    string bios;
    string ram;
    vector<string> batteries;
};

// ==========================================
// STRING UTILITIES
// ==========================================

string toUTF8(const wstring& input) {

    if (input.empty())
        return "";

    int size = WideCharToMultiByte(
        CP_UTF8,
        0,
        input.c_str(),
        -1,
        NULL,
        0,
        NULL,
        NULL
    );

    if (size <= 0)
        return "";

    vector<char> buffer(size);

    WideCharToMultiByte(
        CP_UTF8,
        0,
        input.c_str(),
        -1,
        buffer.data(),
        size,
        NULL,
        NULL
    );

    return string(buffer.data());
}

string normalize(string value) {
    transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](unsigned char c) {
            return static_cast<char>(tolower(c));
        }
    );

    return value;
}

// ==========================================
// WMI QUERY ENGINE
// ==========================================

vector<string> queryWMI(
    IWbemServices* service,
    const wstring& query,
    const wstring& property
) {
    vector<string> results;

    IEnumWbemClassObject* enumerator = nullptr;

    HRESULT hr = service->ExecQuery(
        bstr_t(L"WQL"),
        bstr_t(query.c_str()),
        WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY,
        nullptr,
        &enumerator
    );

    if (FAILED(hr) || !enumerator) {
        return results;
    }

    IWbemClassObject* object = nullptr;
    ULONG returned = 0;

    while (enumerator->Next(
        WBEM_INFINITE,
        1,
        &object,
        &returned
    ) == S_OK) {

        VARIANT value;
        VariantInit(&value);

        hr = object->Get(
            property.c_str(),
            0,
            &value,
            nullptr,
            nullptr
        );

        if (SUCCEEDED(hr) && value.vt != VT_NULL &&
            value.vt != VT_EMPTY) {

            VARIANT converted;
            VariantInit(&converted);

            if (SUCCEEDED(VariantChangeType(
                &converted, &value, 0, VT_BSTR
            ))) {
                results.push_back(
                    toUTF8(converted.bstrVal
                        ? converted.bstrVal
                        : L"")
                );
            }

            VariantClear(&converted);
        }

        VariantClear(&value);
        object->Release();
    }

    enumerator->Release();

    return results;
}

// ==========================================
// GET FIRST WMI RESULT
// ==========================================

string getFirst(
    IWbemServices* service,
    const wstring& query,
    const wstring& property
) {
    vector<string> data = queryWMI(
        service, query, property
    );

    if (data.empty()) {
        return "Unknown";
    }

    return data[0];
}

// ==========================================
// HARDWARE SCANNER
// ==========================================

SystemInfo scanSystem(IWbemServices* service) {

    SystemInfo info;

    cout << "\n[+] Scanning system...\n";

    // Computer manufacturer
    info.manufacturer = getFirst(
        service,
        L"SELECT * FROM Win32_ComputerSystem",
        L"Manufacturer"
    );

    cout << "[+] Manufacturer detected\n";

    // Computer model
    info.model = getFirst(
        service,
        L"SELECT * FROM Win32_ComputerSystem",
        L"Model"
    );

    cout << "[+] Computer model detected\n";

    // CPU
    info.cpu = getFirst(
        service,
        L"SELECT * FROM Win32_Processor",
        L"Name"
    );

    cout << "[+] CPU detected\n";

    // Motherboard
    info.motherboard = getFirst(
        service,
        L"SELECT * FROM Win32_BaseBoard",
        L"Product"
    );

    cout << "[+] Motherboard detected\n";

    // BIOS
    info.bios = getFirst(
        service,
        L"SELECT * FROM Win32_BIOS",
        L"SMBIOSBIOSVersion"
    );

    cout << "[+] BIOS detected\n";

    // RAM
    vector<string> memory = queryWMI(
        service,
        L"SELECT * FROM Win32_PhysicalMemory",
        L"Capacity"
    );

    unsigned long long totalRAM = 0;

    for (const string& capacity : memory) {
        try {
            totalRAM += stoull(capacity);
        }
        catch (...) {
            // Ignore invalid memory values
        }
    }

    if (totalRAM > 0) {
        info.ram = to_string(
            totalRAM / (1024ULL * 1024ULL * 1024ULL)
        ) + " GB";
    }
    else {
        info.ram = "Unknown";
    }

    cout << "[+] RAM detected\n";

    // Battery
    info.batteries = queryWMI(
        service,
        L"SELECT * FROM Win32_Battery",
        L"Name"
    );

    if (info.batteries.empty()) {
        cout << "[-] No battery detected by WMI\n";
    }
    else {
        cout << "[+] Battery detected\n";
    }

    cout << "\n[+] System scan completed!\n";

    return info;
}

// ==========================================
// DISPLAY SYSTEM INFORMATION
// ==========================================

void showSystemInfo(const SystemInfo& info) {

    cout << "\n========== SYSTEM INFORMATION ==========\n";

    cout << "Manufacturer : " << info.manufacturer << "\n";
    cout << "Model        : " << info.model << "\n";
    cout << "CPU          : " << info.cpu << "\n";
    cout << "Motherboard  : " << info.motherboard << "\n";
    cout << "BIOS         : " << info.bios << "\n";
    cout << "RAM          : " << info.ram << "\n";

    cout << "Batteries:\n";

    if (info.batteries.empty()) {
        cout << "  No battery information available\n";
    }
    else {
        for (const string& battery : info.batteries) {
            cout << "  - " << battery << "\n";
        }
    }

    cout << "========================================\n";
}

// ==========================================
// COMPATIBILITY DATABASE
// ==========================================

bool checkCompatibility(
    const string& laptop,
    const string& battery,
    bool& found
) {
    ifstream file("compatibility.csv");

    found = false;

    if (!file.is_open()) {
        cout << "\n[!] Database file not found!\n";
        return false;
    }

    string line;

    // Skip CSV header
    getline(file, line);

    while (getline(file, line)) {

        stringstream stream(line);

        string databaseLaptop;
        string databaseBattery;
        string compatibility;

        if (!getline(stream, databaseLaptop, ',')) continue;
        if (!getline(stream, databaseBattery, ',')) continue;
        if (!getline(stream, compatibility, ',')) continue;

        databaseLaptop = normalize(databaseLaptop);
        databaseBattery = normalize(databaseBattery);
        compatibility = normalize(compatibility);

        if (
            databaseLaptop == normalize(laptop) &&
            databaseBattery == normalize(battery)
        ) {
            found = true;

            file.close();

            return compatibility == "true";
        }
    }

    file.close();

    return false;
}

// ==========================================
// USER INTERFACE
// ==========================================

void runCompatibilityScanner(const SystemInfo& info) {

    cout << "\nWhat component do you want to check?\n";

    cout << "Available components:\n";
    cout << "1. Battery\n";
    cout << "0. Exit\n";

    cout << "\nSelect: ";

    int choice;

    if (!(cin >> choice)) {
        cout << "\n[!] Invalid input!\n";
        return;
    }

    cin.ignore(10000, '\n');

    if (choice == 0) {
        return;
    }

    if (choice != 1) {
        cout << "\n[!] Unsupported component!\n";
        return;
    }

    string batteryModel;

    cout << "\nEnter battery model:\n> ";

    getline(cin, batteryModel);

    if (batteryModel.empty()) {
        cout << "\n[!] Battery model cannot be empty!\n";
        return;
    }

    cout << "\n[+] Checking compatibility...\n";

    bool found = false;

    bool compatible = checkCompatibility(
        info.model,
        batteryModel,
        found
    );

    cout << "\n========== RESULT ==========\n";

    if (!found) {
        cout << "RESULT: UNKNOWN\n";
        cout << "No matching database record was found.\n";
    }
    else if (compatible) {
        cout << "RESULT: TRUE\n";
        cout << "This battery is marked compatible.\n";
    }
    else {
        cout << "RESULT: FALSE\n";
        cout << "This battery is marked incompatible.\n";
    }

    cout << "============================\n";
}

// ==========================================
// MAIN
// ==========================================

int main() {

    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    cout << "========================================\n";
    cout << "   HARDWARE COMPATIBILITY SCANNER\n";
    cout << "========================================\n";

    // Initialize COM
    HRESULT hr = CoInitializeEx(
        nullptr,
        COINIT_MULTITHREADED
    );

    if (FAILED(hr)) {
        cout << "\n[!] COM initialization failed!\n";
        return 1;
    }

    // Initialize WMI security
    hr = CoInitializeSecurity(
        nullptr,
        -1,
        nullptr,
        nullptr,
        RPC_C_AUTHN_LEVEL_DEFAULT,
        RPC_C_IMP_LEVEL_IMPERSONATE,
        nullptr,
        EOAC_NONE,
        nullptr
    );

    if (FAILED(hr)) {
        cout << "\n[!] WMI security initialization failed!\n";
        CoUninitialize();
        return 1;
    }

    // Connect to WMI
    IWbemLocator* locator = nullptr;

    hr = CoCreateInstance(
        CLSID_WbemLocator,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_IWbemLocator,
        reinterpret_cast<void**>(&locator)
    );

    if (FAILED(hr)) {
        cout << "\n[!] WMI locator creation failed!\n";
        CoUninitialize();
        return 1;
    }

    IWbemServices* service = nullptr;

    hr = locator->ConnectServer(
        _bstr_t(L"ROOT\\CIMV2"),
        nullptr,
        nullptr,
        nullptr,
        0,
        nullptr,
        nullptr,
        &service
    );

    if (FAILED(hr)) {
        cout << "\n[!] WMI connection failed!\n";
        locator->Release();
        CoUninitialize();
        return 1;
    }

    // Configure WMI connection security
    hr = CoSetProxyBlanket(
        service,
        RPC_C_AUTHN_WINNT,
        RPC_C_AUTHZ_NONE,
        nullptr,
        RPC_C_AUTHN_LEVEL_CALL,
        RPC_C_IMP_LEVEL_IMPERSONATE,
        nullptr,
        EOAC_NONE
    );

    if (FAILED(hr)) {
        cout << "\n[!] WMI proxy configuration failed!\n";
        service->Release();
        locator->Release();
        CoUninitialize();
        return 1;
    }

    // Scan hardware
    SystemInfo system = scanSystem(service);

    showSystemInfo(system);

    // Start compatibility interface
    runCompatibilityScanner(system);

    // Release resources
    service->Release();
    locator->Release();

    CoUninitialize();

    cout << "\n[+] Program terminated.\n";

    return 0;
}

