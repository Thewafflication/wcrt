/** @file wfc-component-client.c @brief Exercises WFC DLL exports through their
 * Windows ABI. */

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#define COBJMACROS
#include <windows.h>
#include <oleauto.h>

typedef BSTR (WINAPI *reverse_bstr)(const wchar_t *input);
typedef HRESULT (WINAPI *can_unload)(void);
typedef HRESULT(WINAPI *get_factory)(
    REFCLSID class_id, REFIID interface_id, void **factory);

static int check_vbrun(HMODULE module)
{
    FARPROC named = GetProcAddress(module, "rtcStrReverse");
    FARPROC ordinal = GetProcAddress(module, (const char *)(uintptr_t)713);
    BSTR input;
    BSTR reversed;
    int passed;
    if (named == NULL || named != ordinal) return 1;
    input = SysAllocString(L"WCRT");
    if (input == NULL) return 2;
    reversed = ((reverse_bstr)named)(input);
    passed = reversed != NULL && wcscmp(reversed, L"TRCW") == 0;
    SysFreeString(reversed);
    SysFreeString(input);
    if (!passed) return 3;
    return puts("WFC VB runtime BSTR probe passed") < 0;
}

static int check_type_library(HMODULE module)
{
    static const GUID library_id = {0xa5626876, 0x1b8d, 0x53e5,
        {0x9d, 0x50, 0x95, 0x5e, 0x6a, 0xeb, 0x09, 0x5c}};
    wchar_t path[MAX_PATH];
    DWORD length = GetModuleFileNameW(module, path, MAX_PATH);
    ITypeLib *library = NULL;
    TLIBATTR *attributes = NULL;
    int passed = 0;
    if (length == 0 || length >= MAX_PATH) return 10;
    if (FAILED(LoadTypeLibEx(path, REGKIND_NONE, &library))) return 11;
    if (SUCCEEDED(ITypeLib_GetLibAttr(library, &attributes))) {
        passed = IsEqualGUID(&attributes->guid, &library_id) &&
                 attributes->wMajorVerNum == 6 &&
                 attributes->wMinorVerNum == 1 &&
                 attributes->syskind ==
                     (sizeof(void *) == 4 ? SYS_WIN32 : SYS_WIN64);
        ITypeLib_ReleaseTLibAttr(library, attributes);
    }
    ITypeLib_Release(library);
    return passed ? 0 : 12;
}

static int check_com(HMODULE module, const char *component)
{
    static const GUID absent_id;
    static const struct {
        const char *module;
        const wchar_t *class_id;
    } classes[] = {
        {"mscomctl.ocx", L"{05B6AB6B-6444-5494-AFE6-1D8431CB104B}"},
        {"mscomct2.ocx", L"{7F0C74C8-0C87-5AE2-A134-DAD91A6F99F7}"},
        {"comdlg32.ocx", L"{CF6A2C7A-4FCB-5C54-9568-046A730724E8}"},
        {"mswinsck.ocx", L"{321E9CDB-8E15-5447-9E85-37085D23CD1E}"},
        {"msado15.dll", L"{2A83196F-06D7-5B78-A8D4-D05306BADCD5}"}
    };
    can_unload unload = (can_unload)GetProcAddress(module, "DllCanUnloadNow");
    get_factory factory =
        (get_factory)GetProcAddress(module, "DllGetClassObject");
    void *result = NULL;
    CLSID class_id;
    IClassFactory *class_factory;
    HRESULT created;
    size_t index;
    int type_library_status;
    if (unload == NULL || factory == NULL || unload() != S_OK) return 4;
    if (factory(&absent_id, &absent_id, &result) != CLASS_E_CLASSNOTAVAILABLE ||
        result != NULL)
        return 5;
    for (index = 0; index < sizeof(classes) / sizeof(classes[0]); ++index) {
        if (strcmp(component, classes[index].module) == 0) break;
    }
    if (index == sizeof(classes) / sizeof(classes[0]) ||
        FAILED(CLSIDFromString(classes[index].class_id, &class_id))) return 6;
    if (factory(&class_id, &IID_IClassFactory, &result) != S_OK ||
        result == NULL)
        return 7;
    class_factory = (IClassFactory *)result;
    result = NULL;
    created = IClassFactory_CreateInstance(
        class_factory, NULL, &IID_IUnknown, &result);
    IClassFactory_Release(class_factory);
    if (created != S_OK || result == NULL) return 8;
    IUnknown_Release((IUnknown *)result);
    if (unload() != S_OK) return 9;
    if (strcmp(component, "msado15.dll") == 0) {
        type_library_status = check_type_library(module);
        if (type_library_status != 0) return type_library_status;
    }
    return puts("WFC COM component loader probe passed") < 0;
}

int main(int argc, char **argv)
{
    HMODULE module;
    int status;
    if (argc != 3) return 90;
    module = LoadLibraryA(argv[2]);
    if (module == NULL) return 91;
    status = strcmp(argv[1], "msvbvm60.dll") == 0 ? check_vbrun(module)
                                                  : check_com(module, argv[1]);
    if (!FreeLibrary(module)) return 92;
    return status;
}
