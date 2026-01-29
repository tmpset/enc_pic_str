/*
 * Example 4: Advanced PEB/LDR Manual Function Resolution
 *
 * This example demonstrates advanced techniques for obfuscated string usage:
 * - Manual DLL resolution via PEB (Process Environment Block)
 * - Manual function resolution without Import Address Table
 * - Custom CRT entry point (no standard library dependencies)
 * - Position-independent code suitable for shellcode
 */

#include "pic_str.h"
#include <windows.h>
#include <stdint.h>
#include <intrin.h>

// ============================================================================
// PEB/LDR Structures (Required for Manual Resolution)
// ============================================================================

typedef struct _UNICODE_STR {
  USHORT Length;
  USHORT MaximumLength;
  PWSTR pBuffer;
} UNICODE_STR, *PUNICODE_STR;

typedef struct _LDR_DATA_TABLE_ENTRY {
  LIST_ENTRY InMemoryOrderModuleList;
  LIST_ENTRY InInitializationOrderModuleList;
  PVOID DllBase;
  PVOID EntryPoint;
  ULONG SizeOfImage;
  UNICODE_STR FullDllName;
  UNICODE_STR BaseDllName;
  ULONG Flags;
  SHORT LoadCount;
  SHORT TlsIndex;
  LIST_ENTRY HashTableEntry;
  ULONG TimeDateStamp;
} LDR_DATA_TABLE_ENTRY, *PLDR_DATA_TABLE_ENTRY;

typedef struct _PEB_LDR_DATA {
  DWORD dwLength;
  DWORD dwInitialized;
  LPVOID lpSsHandle;
  LIST_ENTRY InLoadOrderModuleList;
  LIST_ENTRY InMemoryOrderModuleList;
  LIST_ENTRY InInitializationOrderModuleList;
  LPVOID lpEntryInProgress;
} PEB_LDR_DATA, *PPEB_LDR_DATA;

typedef struct __PEB {
  BYTE bInheritedAddressSpace;
  BYTE bReadImageFileExecOptions;
  BYTE bBeingDebugged;
  BYTE bSpareBool;
  LPVOID lpMutant;
  LPVOID lpImageBaseAddress;
  PPEB_LDR_DATA pLdr;
  LPVOID lpProcessParameters;
  LPVOID lpSubSystemData;
  LPVOID lpProcessHeap;
  PRTL_CRITICAL_SECTION pFastPebLock;
  LPVOID lpFastPebLockRoutine;
  LPVOID lpFastPebUnlockRoutine;
  DWORD dwEnvironmentUpdateCount;
  LPVOID lpKernelCallbackTable;
  DWORD dwSystemReserved;
  DWORD dwAtlThunkSListPtr32;
} _PEB, *_PPEB;

#define PTR_OFFSET(x, y) ((void *)(x) + (ULONG)(y))

typedef struct {
  IMAGE_DOS_HEADER *DosHeader;
  IMAGE_NT_HEADERS *NtHeaders;
  IMAGE_OPTIONAL_HEADER *OptionalHeader;
} DLLDATA;

// ============================================================================
// Function Prototypes
// ============================================================================

typedef VOID(WINAPI *pOutputDebugStringA)(LPCSTR lpOutputString);
typedef int(WINAPI *pMessageBoxA)(HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType);
typedef int(WINAPI *pMessageBoxW)(HWND hWnd, LPCWSTR lpText, LPCWSTR lpCaption, UINT uType);
typedef HMODULE(WINAPI *pLoadLibraryA)(LPCSTR lpLibFileName);

// ============================================================================
// String Helpers
// ============================================================================

static inline int my_stricmp(const char *s1, const char *s2) {
  while (*s1 && *s2) {
    char c1 = *s1;
    char c2 = *s2;
    if (c1 >= 'a' && c1 <= 'z')
      c1 -= 32;
    if (c2 >= 'a' && c2 <= 'z')
      c2 -= 32;
    if (c1 != c2)
      return c1 - c2;
    s1++;
    s2++;
  }
  return *s1 - *s2;
}

static inline int my_strlen(const char *s) {
  int len = 0;
  while (*s++)
    len++;
  return len;
}

static inline int my_wcslen(const wchar_t *s) {
  int len = 0;
  while (*s++)
    len++;
  return len;
}

// ============================================================================
// Resolution Logic
// ============================================================================

HANDLE findModuleByName(const char *moduleName) {
  _PEB *pPEB;
  LDR_DATA_TABLE_ENTRY *pEntry;
  LDR_DATA_TABLE_ENTRY *pFirstEntry;
  char ansiName[256];
  USHORT counter;

#if defined(_WIN64)
  pPEB = (_PEB *)__readgsqword(0x60);
#elif defined(_WIN32)
  pPEB = (_PEB *)__readfsdword(0x30);
#endif

  if (!pPEB || !pPEB->pLdr)
    return NULL;

  pEntry = (LDR_DATA_TABLE_ENTRY *)pPEB->pLdr->InMemoryOrderModuleList.Flink;
  pFirstEntry = pEntry;

  while (pEntry) {
    if (!pEntry->BaseDllName.pBuffer || pEntry->BaseDllName.Length == 0)
      goto next_entry;

    char *name = (char *)pEntry->BaseDllName.pBuffer;
    counter = pEntry->BaseDllName.Length / 2;
    if (counter > 255)
      counter = 255;

    for (USHORT i = 0; i < counter; i++)
      ansiName[i] = name[i * 2];
    ansiName[counter] = 0;

    if (my_stricmp(ansiName, moduleName) == 0)
      return (HANDLE)pEntry->DllBase;

  next_entry:
    pEntry = (LDR_DATA_TABLE_ENTRY *)pEntry->InMemoryOrderModuleList.Flink;
    if (pEntry == pFirstEntry)
      break;
  }
  return NULL;
}

void ParseDLL(char *src, DLLDATA *data) {
  data->DosHeader = (IMAGE_DOS_HEADER *)src;
  data->NtHeaders = (IMAGE_NT_HEADERS *)(src + data->DosHeader->e_lfanew);
  data->OptionalHeader = (IMAGE_OPTIONAL_HEADER *)&(data->NtHeaders->OptionalHeader);
}

FARPROC findFunctionByName(HANDLE src, const char *wantedFunction) {
  DLLDATA data;
  ParseDLL((char *)src, &data);

  IMAGE_DATA_DIRECTORY *exportTableHdr = data.OptionalHeader->DataDirectory + IMAGE_DIRECTORY_ENTRY_EXPORT;
  IMAGE_EXPORT_DIRECTORY *exportDir = (IMAGE_EXPORT_DIRECTORY *)PTR_OFFSET(src, exportTableHdr->VirtualAddress);

  DWORD *exportName = (DWORD *)PTR_OFFSET(src, exportDir->AddressOfNames);
  WORD *exportOrdinal = (WORD *)PTR_OFFSET(src, exportDir->AddressOfNameOrdinals);

  for (DWORD i = 0; i < exportDir->NumberOfNames; i++) {
    char *funcName = (char *)PTR_OFFSET(src, exportName[i]);
    if (my_stricmp(funcName, wantedFunction) == 0) {
      DWORD *exportAddress = PTR_OFFSET(src, exportDir->AddressOfFunctions);
      return (FARPROC)PTR_OFFSET(src, *(exportAddress + exportOrdinal[i]));
    }
  }
  return NULL;
}

// ============================================================================
// Test Helper
// ============================================================================

void test_log(pOutputDebugStringA dbgStr, const char *msg) {
  if (dbgStr) {
    dbgStr(msg);
  }
}

// ============================================================================
// Main Test Execution
// ============================================================================

__attribute__((noinline)) static inline void RealMain();

int WinMainCRTStartup() {
  __asm__ __volatile__("and $0xFFFFFFFFFFFFFFF0, %%rsp \n\t"
                       "sub $0x20, %%rsp \n\t"
                       "call %P0 \n\t"
                       "add $0x20, %%rsp \n\t"
                       :
                       : "i"(RealMain)
                       : "memory", "cc");
  return 0;
}

__attribute__((noinline)) static inline void RealMain() {
  // Resolve functions
  HANDLE kernel32 = findModuleByName(pic_str("KERNEL32.DLL"));
  if (!kernel32)
    return;

  pOutputDebugStringA dbgStr = (pOutputDebugStringA)findFunctionByName(kernel32, pic_str("OutputDebugStringA"));
  pLoadLibraryA LoadLib = (pLoadLibraryA)findFunctionByName(kernel32, pic_str("LoadLibraryA"));

  HANDLE user32 = findModuleByName(pic_str("USER32.DLL"));
  if (!user32 && LoadLib) {
    user32 = (HANDLE)LoadLib(pic_str("USER32.DLL"));
  }

  if (!user32) {
    test_log(dbgStr, pic_str("[ERROR] Cannot load User32"));
    return;
  }

  pMessageBoxA MsgBoxA = (pMessageBoxA)findFunctionByName(user32, pic_str("MessageBoxA"));
  pMessageBoxW MsgBoxW = (pMessageBoxW)findFunctionByName(user32, pic_str("MessageBoxW"));

  // ==========================================================================
  // TEST SUITE
  // ==========================================================================

  test_log(dbgStr, pic_str("=== PIC String Obfuscator Advanced Test ===\n"));

  if (MsgBoxA) {
    MsgBoxA(NULL, pic_str("This example uses manual DLL/function resolution!"), pic_str("Advanced Example"),
            MB_OK | MB_ICONINFORMATION);
  }

  if (MsgBoxW) {
    MsgBoxW(NULL, pic_str(L"Wide strings with manual resolution \u2764"), pic_str(L"Unicode Support"),
            MB_OK | MB_ICONINFORMATION);
  }

  if (MsgBoxA) {
    MsgBoxA(NULL, pic_str("All strings are obfuscated and resolved at runtime!"), pic_str("Complete"),
            MB_OK | MB_ICONINFORMATION);
  }
}
