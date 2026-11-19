typedef unsigned char   undefined;

typedef unsigned char    bool;
typedef unsigned char    byte;
typedef unsigned int    dword;
typedef pointer32 ImageBaseOffset32;

typedef long long    longlong;
typedef unsigned char    uchar;
typedef unsigned int    uint;
typedef unsigned long    ulong;
typedef unsigned long long    ulonglong;
typedef unsigned char    undefined1;
typedef unsigned short    undefined2;
typedef unsigned int    undefined4;
typedef unsigned long long    undefined8;
typedef unsigned short    ushort;
typedef short    wchar_t;
typedef unsigned short    word;
#define unkbyte9   unsigned long long
#define unkbyte10   unsigned long long
#define unkbyte11   unsigned long long
#define unkbyte12   unsigned long long
#define unkbyte13   unsigned long long
#define unkbyte14   unsigned long long
#define unkbyte15   unsigned long long
#define unkbyte16   unsigned long long

#define unkuint9   unsigned long long
#define unkuint10   unsigned long long
#define unkuint11   unsigned long long
#define unkuint12   unsigned long long
#define unkuint13   unsigned long long
#define unkuint14   unsigned long long
#define unkuint15   unsigned long long
#define unkuint16   unsigned long long

#define unkint9   long long
#define unkint10   long long
#define unkint11   long long
#define unkint12   long long
#define unkint13   long long
#define unkint14   long long
#define unkint15   long long
#define unkint16   long long

#define unkfloat1   float
#define unkfloat2   float
#define unkfloat3   float
#define unkfloat5   double
#define unkfloat6   double
#define unkfloat7   double
#define unkfloat9   long double
#define unkfloat11   long double
#define unkfloat12   long double
#define unkfloat13   long double
#define unkfloat14   long double
#define unkfloat15   long double
#define unkfloat16   long double

#define BADSPACEBASE   void
#define code   void

typedef struct _cpinfo _cpinfo, *P_cpinfo;

typedef uint UINT;

typedef uchar BYTE;

struct _cpinfo {
    UINT MaxCharSize;
    BYTE DefaultChar[2];
    BYTE LeadByte[12];
};

typedef struct _cpinfo *LPCPINFO;

typedef struct _FILETIME _FILETIME, *P_FILETIME;

typedef struct _FILETIME *LPFILETIME;

typedef ulong DWORD;

struct _FILETIME {
    DWORD dwLowDateTime;
    DWORD dwHighDateTime;
};

typedef int (*FARPROC)(void);

typedef DWORD *LPDWORD;

typedef ushort WORD;

typedef WORD *LPWORD;

typedef struct HINSTANCE__ HINSTANCE__, *PHINSTANCE__;

struct HINSTANCE__ {
    int unused;
};

typedef struct _FILETIME FILETIME;

typedef int BOOL;

typedef BOOL *LPBOOL;

typedef struct HINSTANCE__ *HINSTANCE;

typedef void *LPCVOID;

typedef void *LPVOID;

typedef HINSTANCE HMODULE;

typedef struct IMAGE_DATA_DIRECTORY IMAGE_DATA_DIRECTORY, *PIMAGE_DATA_DIRECTORY;

struct IMAGE_DATA_DIRECTORY {
    ImageBaseOffset32 VirtualAddress;
    dword Size;
};

typedef struct IMAGE_OPTIONAL_HEADER32 IMAGE_OPTIONAL_HEADER32, *PIMAGE_OPTIONAL_HEADER32;

struct IMAGE_OPTIONAL_HEADER32 {
    word Magic;
    byte MajorLinkerVersion;
    byte MinorLinkerVersion;
    dword SizeOfCode;
    dword SizeOfInitializedData;
    dword SizeOfUninitializedData;
    ImageBaseOffset32 AddressOfEntryPoint;
    ImageBaseOffset32 BaseOfCode;
    ImageBaseOffset32 BaseOfData;
    pointer32 ImageBase;
    dword SectionAlignment;
    dword FileAlignment;
    word MajorOperatingSystemVersion;
    word MinorOperatingSystemVersion;
    word MajorImageVersion;
    word MinorImageVersion;
    word MajorSubsystemVersion;
    word MinorSubsystemVersion;
    dword Win32VersionValue;
    dword SizeOfImage;
    dword SizeOfHeaders;
    dword CheckSum;
    word Subsystem;
    word DllCharacteristics;
    dword SizeOfStackReserve;
    dword SizeOfStackCommit;
    dword SizeOfHeapReserve;
    dword SizeOfHeapCommit;
    dword LoaderFlags;
    dword NumberOfRvaAndSizes;
    struct IMAGE_DATA_DIRECTORY DataDirectory[16];
};

typedef struct IMAGE_SECTION_HEADER IMAGE_SECTION_HEADER, *PIMAGE_SECTION_HEADER;

typedef union Misc Misc, *PMisc;

typedef enum SectionFlags {
    IMAGE_SCN_TYPE_NO_PAD=8,
    IMAGE_SCN_RESERVED_0001=16,
    IMAGE_SCN_CNT_CODE=32,
    IMAGE_SCN_CNT_INITIALIZED_DATA=64,
    IMAGE_SCN_CNT_UNINITIALIZED_DATA=128,
    IMAGE_SCN_LNK_OTHER=256,
    IMAGE_SCN_LNK_INFO=512,
    IMAGE_SCN_RESERVED_0040=1024,
    IMAGE_SCN_LNK_REMOVE=2048,
    IMAGE_SCN_LNK_COMDAT=4096,
    IMAGE_SCN_GPREL=32768,
    IMAGE_SCN_MEM_16BIT=131072,
    IMAGE_SCN_MEM_PURGEABLE=131072,
    IMAGE_SCN_MEM_LOCKED=262144,
    IMAGE_SCN_MEM_PRELOAD=524288,
    IMAGE_SCN_ALIGN_1BYTES=1048576,
    IMAGE_SCN_ALIGN_2BYTES=2097152,
    IMAGE_SCN_ALIGN_4BYTES=3145728,
    IMAGE_SCN_ALIGN_8BYTES=4194304,
    IMAGE_SCN_ALIGN_16BYTES=5242880,
    IMAGE_SCN_ALIGN_32BYTES=6291456,
    IMAGE_SCN_ALIGN_64BYTES=7340032,
    IMAGE_SCN_ALIGN_128BYTES=8388608,
    IMAGE_SCN_ALIGN_256BYTES=9437184,
    IMAGE_SCN_ALIGN_512BYTES=10485760,
    IMAGE_SCN_ALIGN_1024BYTES=11534336,
    IMAGE_SCN_ALIGN_2048BYTES=12582912,
    IMAGE_SCN_ALIGN_4096BYTES=13631488,
    IMAGE_SCN_ALIGN_8192BYTES=14680064,
    IMAGE_SCN_LNK_NRELOC_OVFL=16777216,
    IMAGE_SCN_MEM_DISCARDABLE=33554432,
    IMAGE_SCN_MEM_NOT_CACHED=67108864,
    IMAGE_SCN_MEM_NOT_PAGED=134217728,
    IMAGE_SCN_MEM_SHARED=268435456,
    IMAGE_SCN_MEM_EXECUTE=536870912,
    IMAGE_SCN_MEM_READ=1073741824,
    IMAGE_SCN_MEM_WRITE=2147483648
} SectionFlags;

union Misc {
    dword PhysicalAddress;
    dword VirtualSize;
};

struct IMAGE_SECTION_HEADER {
    char Name[8];
    union Misc Misc;
    ImageBaseOffset32 VirtualAddress;
    dword SizeOfRawData;
    dword PointerToRawData;
    dword PointerToRelocations;
    dword PointerToLinenumbers;
    word NumberOfRelocations;
    word NumberOfLinenumbers;
    enum SectionFlags Characteristics;
};

typedef struct IMAGE_FILE_HEADER IMAGE_FILE_HEADER, *PIMAGE_FILE_HEADER;

struct IMAGE_FILE_HEADER {
    word Machine; // 332
    word NumberOfSections;
    dword TimeDateStamp;
    dword PointerToSymbolTable;
    dword NumberOfSymbols;
    word SizeOfOptionalHeader;
    word Characteristics;
};

typedef struct IMAGE_NT_HEADERS32 IMAGE_NT_HEADERS32, *PIMAGE_NT_HEADERS32;

struct IMAGE_FILE_HEADER {
    word Machine; // 332
    word NumberOfSections;
    dword TimeDateStamp;
    dword PointerToSymbolTable;
    dword NumberOfSymbols;
    word SizeOfOptionalHeader;
    word Characteristics;
};

struct IMAGE_OPTIONAL_HEADER32 {
    word Magic;
    byte MajorLinkerVersion;
    byte MinorLinkerVersion;
    dword SizeOfCode;
    dword SizeOfInitializedData;
    dword SizeOfUninitializedData;
    ImageBaseOffset32 AddressOfEntryPoint;
    ImageBaseOffset32 BaseOfCode;
    ImageBaseOffset32 BaseOfData;
    pointer32 ImageBase;
    dword SectionAlignment;
    dword FileAlignment;
    word MajorOperatingSystemVersion;
    word MinorOperatingSystemVersion;
    word MajorImageVersion;
    word MinorImageVersion;
    word MajorSubsystemVersion;
    word MinorSubsystemVersion;
    dword Win32VersionValue;
    dword SizeOfImage;
    dword SizeOfHeaders;
    dword CheckSum;
    word Subsystem;
    word DllCharacteristics;
    dword SizeOfStackReserve;
    dword SizeOfStackCommit;
    dword SizeOfHeapReserve;
    dword SizeOfHeapCommit;
    dword LoaderFlags;
    dword NumberOfRvaAndSizes;
    struct IMAGE_DATA_DIRECTORY DataDirectory[16];
};

struct IMAGE_NT_HEADERS32 {
    char Signature[4];
    struct IMAGE_FILE_HEADER FileHeader;
    struct IMAGE_OPTIONAL_HEADER32 OptionalHeader;
};

typedef struct _COORD _COORD, *P_COORD;

typedef struct _COORD COORD;

typedef short SHORT;

struct _COORD {
    SHORT X;
    SHORT Y;
};

typedef struct _SMALL_RECT _SMALL_RECT, *P_SMALL_RECT;

typedef struct _SMALL_RECT SMALL_RECT;

struct _SMALL_RECT {
    SHORT Left;
    SHORT Top;
    SHORT Right;
    SHORT Bottom;
};

typedef struct _WINDOW_BUFFER_SIZE_RECORD _WINDOW_BUFFER_SIZE_RECORD, *P_WINDOW_BUFFER_SIZE_RECORD;

typedef struct _WINDOW_BUFFER_SIZE_RECORD WINDOW_BUFFER_SIZE_RECORD;

struct _WINDOW_BUFFER_SIZE_RECORD {
    COORD dwSize;
};

typedef struct _FOCUS_EVENT_RECORD _FOCUS_EVENT_RECORD, *P_FOCUS_EVENT_RECORD;

struct _FOCUS_EVENT_RECORD {
    BOOL bSetFocus;
};

typedef struct _INPUT_RECORD _INPUT_RECORD, *P_INPUT_RECORD;

typedef union _union_961 _union_961, *P_union_961;

typedef struct _KEY_EVENT_RECORD _KEY_EVENT_RECORD, *P_KEY_EVENT_RECORD;

typedef struct _KEY_EVENT_RECORD KEY_EVENT_RECORD;

typedef struct _MOUSE_EVENT_RECORD _MOUSE_EVENT_RECORD, *P_MOUSE_EVENT_RECORD;

typedef struct _MOUSE_EVENT_RECORD MOUSE_EVENT_RECORD;

typedef struct _MENU_EVENT_RECORD _MENU_EVENT_RECORD, *P_MENU_EVENT_RECORD;

typedef struct _MENU_EVENT_RECORD MENU_EVENT_RECORD;

typedef struct _FOCUS_EVENT_RECORD FOCUS_EVENT_RECORD;

typedef union _union_955 _union_955, *P_union_955;

typedef wchar_t WCHAR;

typedef char CHAR;

union _union_961 {
    KEY_EVENT_RECORD KeyEvent;
    MOUSE_EVENT_RECORD MouseEvent;
    WINDOW_BUFFER_SIZE_RECORD WindowBufferSizeEvent;
    MENU_EVENT_RECORD MenuEvent;
    FOCUS_EVENT_RECORD FocusEvent;
};

union _union_955 {
    WCHAR UnicodeChar;
    CHAR AsciiChar;
};

struct _MOUSE_EVENT_RECORD {
    COORD dwMousePosition;
    DWORD dwButtonState;
    DWORD dwControlKeyState;
    DWORD dwEventFlags;
};

struct _MENU_EVENT_RECORD {
    UINT dwCommandId;
};

struct _INPUT_RECORD {
    WORD EventType;
    union _union_961 Event;
};

struct _KEY_EVENT_RECORD {
    BOOL bKeyDown;
    WORD wRepeatCount;
    WORD wVirtualKeyCode;
    WORD wVirtualScanCode;
    union _union_955 uChar;
    DWORD dwControlKeyState;
};

typedef struct _CONSOLE_SCREEN_BUFFER_INFO _CONSOLE_SCREEN_BUFFER_INFO, *P_CONSOLE_SCREEN_BUFFER_INFO;

struct _CONSOLE_SCREEN_BUFFER_INFO {
    COORD dwSize;
    COORD dwCursorPosition;
    WORD wAttributes;
    SMALL_RECT srWindow;
    COORD dwMaximumWindowSize;
};

typedef struct _INPUT_RECORD *PINPUT_RECORD;

typedef struct _CONSOLE_SCREEN_BUFFER_INFO *PCONSOLE_SCREEN_BUFFER_INFO;

typedef BOOL (*PHANDLER_ROUTINE)(DWORD);

typedef struct _OVERLAPPED _OVERLAPPED, *P_OVERLAPPED;

typedef ulong ULONG_PTR;

typedef union _union_518 _union_518, *P_union_518;

typedef void *HANDLE;

typedef struct _struct_519 _struct_519, *P_struct_519;

typedef void *PVOID;

struct _struct_519 {
    DWORD Offset;
    DWORD OffsetHigh;
};

union _union_518 {
    struct _struct_519 s;
    PVOID Pointer;
};

struct _OVERLAPPED {
    ULONG_PTR Internal;
    ULONG_PTR InternalHigh;
    union _union_518 u;
    HANDLE hEvent;
};

typedef struct _SECURITY_ATTRIBUTES _SECURITY_ATTRIBUTES, *P_SECURITY_ATTRIBUTES;

struct _SECURITY_ATTRIBUTES {
    DWORD nLength;
    LPVOID lpSecurityDescriptor;
    BOOL bInheritHandle;
};

typedef struct _TIME_ZONE_INFORMATION _TIME_ZONE_INFORMATION, *P_TIME_ZONE_INFORMATION;

typedef struct _TIME_ZONE_INFORMATION *LPTIME_ZONE_INFORMATION;

typedef long LONG;

typedef struct _SYSTEMTIME _SYSTEMTIME, *P_SYSTEMTIME;

typedef struct _SYSTEMTIME SYSTEMTIME;

struct _TIME_ZONE_INFORMATION {
    LONG Bias;
    WCHAR StandardName[32];
    SYSTEMTIME StandardDate;
    LONG StandardBias;
    WCHAR DaylightName[32];
    SYSTEMTIME DaylightDate;
    LONG DaylightBias;
};

struct _SYSTEMTIME {
    WORD wYear;
    WORD wMonth;
    WORD wDayOfWeek;
    WORD wDay;
    WORD wHour;
    WORD wMinute;
    WORD wSecond;
    WORD wMilliseconds;
};

typedef struct _WIN32_FIND_DATAA _WIN32_FIND_DATAA, *P_WIN32_FIND_DATAA;

struct _WIN32_FIND_DATAA {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime;
    FILETIME ftLastAccessTime;
    FILETIME ftLastWriteTime;
    DWORD nFileSizeHigh;
    DWORD nFileSizeLow;
    DWORD dwReserved0;
    DWORD dwReserved1;
    CHAR cFileName[260];
    CHAR cAlternateFileName[14];
};

typedef struct _MEMORYSTATUS _MEMORYSTATUS, *P_MEMORYSTATUS;

typedef ULONG_PTR SIZE_T;

struct _MEMORYSTATUS {
    DWORD dwLength;
    DWORD dwMemoryLoad;
    SIZE_T dwTotalPhys;
    SIZE_T dwAvailPhys;
    SIZE_T dwTotalPageFile;
    SIZE_T dwAvailPageFile;
    SIZE_T dwTotalVirtual;
    SIZE_T dwAvailVirtual;
};

typedef DWORD (*PTHREAD_START_ROUTINE)(LPVOID);

typedef PTHREAD_START_ROUTINE LPTHREAD_START_ROUTINE;

typedef struct _OVERLAPPED *LPOVERLAPPED;

typedef struct _SECURITY_ATTRIBUTES *LPSECURITY_ATTRIBUTES;

typedef struct _WIN32_FIND_DATAA *LPWIN32_FIND_DATAA;

typedef struct _MEMORYSTATUS *LPMEMORYSTATUS;

typedef struct _RTL_CRITICAL_SECTION _RTL_CRITICAL_SECTION, *P_RTL_CRITICAL_SECTION;

typedef struct _RTL_CRITICAL_SECTION *PRTL_CRITICAL_SECTION;

typedef PRTL_CRITICAL_SECTION LPCRITICAL_SECTION;

typedef struct _RTL_CRITICAL_SECTION_DEBUG _RTL_CRITICAL_SECTION_DEBUG, *P_RTL_CRITICAL_SECTION_DEBUG;

typedef struct _RTL_CRITICAL_SECTION_DEBUG *PRTL_CRITICAL_SECTION_DEBUG;

typedef struct _LIST_ENTRY _LIST_ENTRY, *P_LIST_ENTRY;

typedef struct _LIST_ENTRY LIST_ENTRY;

struct _RTL_CRITICAL_SECTION {
    PRTL_CRITICAL_SECTION_DEBUG DebugInfo;
    LONG LockCount;
    LONG RecursionCount;
    HANDLE OwningThread;
    HANDLE LockSemaphore;
    ULONG_PTR SpinCount;
};

struct _RTL_CRITICAL_SECTION_DEBUG {
    WORD Type;
    WORD CreatorBackTraceIndex;
    struct _RTL_CRITICAL_SECTION *CriticalSection;
    LIST_ENTRY ProcessLocksList;
    DWORD EntryCount;
    DWORD ContentionCount;
    DWORD Flags;
    WORD CreatorBackTraceIndexHigh;
    WORD SpareWORD;
};

struct _LIST_ENTRY {
    struct _LIST_ENTRY *Flink;
    struct _LIST_ENTRY *Blink;
};

typedef struct _EXCEPTION_POINTERS _EXCEPTION_POINTERS, *P_EXCEPTION_POINTERS;

typedef LONG (*PTOP_LEVEL_EXCEPTION_FILTER)(struct _EXCEPTION_POINTERS *);

typedef struct _EXCEPTION_RECORD _EXCEPTION_RECORD, *P_EXCEPTION_RECORD;

typedef struct _EXCEPTION_RECORD EXCEPTION_RECORD;

typedef EXCEPTION_RECORD *PEXCEPTION_RECORD;

typedef struct _CONTEXT _CONTEXT, *P_CONTEXT;

typedef struct _CONTEXT CONTEXT;

typedef CONTEXT *PCONTEXT;

typedef struct _FLOATING_SAVE_AREA _FLOATING_SAVE_AREA, *P_FLOATING_SAVE_AREA;

typedef struct _FLOATING_SAVE_AREA FLOATING_SAVE_AREA;

struct _EXCEPTION_POINTERS {
    PEXCEPTION_RECORD ExceptionRecord;
    PCONTEXT ContextRecord;
};

struct _EXCEPTION_RECORD {
    DWORD ExceptionCode;
    DWORD ExceptionFlags;
    struct _EXCEPTION_RECORD *ExceptionRecord;
    PVOID ExceptionAddress;
    DWORD NumberParameters;
    ULONG_PTR ExceptionInformation[15];
};

struct _CONTEXT {
    DWORD ContextFlags;
    DWORD Dr0;
    DWORD Dr1;
    DWORD Dr2;
    DWORD Dr3;
    DWORD Dr6;
    DWORD Dr7;
    FLOATING_SAVE_AREA FloatSave;
    DWORD SegGs;
    DWORD SegFs;
    DWORD SegEs;
    DWORD SegDs;
    DWORD Edi;
    DWORD Esi;
    DWORD Ebx;
    DWORD Edx;
    DWORD Ecx;
    DWORD Eax;
    DWORD Ebp;
    DWORD Eip;
    DWORD SegCs;
    DWORD EFlags;
    DWORD Esp;
    DWORD SegSs;
    BYTE ExtendedRegisters[512];
};

struct _FLOATING_SAVE_AREA {
    DWORD ControlWord;
    DWORD StatusWord;
    DWORD TagWord;
    DWORD ErrorOffset;
    DWORD ErrorSelector;
    DWORD DataOffset;
    DWORD DataSelector;
    BYTE RegisterArea[80];
    DWORD Cr0NpxState;
};

typedef struct _SYSTEMTIME *LPSYSTEMTIME;

typedef PTOP_LEVEL_EXCEPTION_FILTER LPTOP_LEVEL_EXCEPTION_FILTER;

typedef struct _MEMORY_BASIC_INFORMATION _MEMORY_BASIC_INFORMATION, *P_MEMORY_BASIC_INFORMATION;

struct _MEMORY_BASIC_INFORMATION {
    PVOID BaseAddress;
    PVOID AllocationBase;
    DWORD AllocationProtect;
    SIZE_T RegionSize;
    DWORD State;
    DWORD Protect;
    DWORD Type;
};

typedef CHAR *LPSTR;

typedef CHAR *LPCSTR;

typedef struct _MEMORY_BASIC_INFORMATION *PMEMORY_BASIC_INFORMATION;

typedef LONG *PLONG;

typedef CHAR *LPCH;

typedef WCHAR *LPWSTR;

typedef WCHAR *LPCWSTR;

typedef char *va_list;

typedef struct IMAGE_DOS_HEADER IMAGE_DOS_HEADER, *PIMAGE_DOS_HEADER;

struct IMAGE_DOS_HEADER {
    char e_magic[2]; // Magic number
    word e_cblp; // Bytes of last page
    word e_cp; // Pages in file
    word e_crlc; // Relocations
    word e_cparhdr; // Size of header in paragraphs
    word e_minalloc; // Minimum extra paragraphs needed
    word e_maxalloc; // Maximum extra paragraphs needed
    word e_ss; // Initial (relative) SS value
    word e_sp; // Initial SP value
    word e_csum; // Checksum
    word e_ip; // Initial IP value
    word e_cs; // Initial (relative) CS value
    word e_lfarlc; // File address of relocation table
    word e_ovno; // Overlay number
    word e_res[4][4]; // Reserved words
    word e_oemid; // OEM identifier (for e_oeminfo)
    word e_oeminfo; // OEM information; e_oemid specific
    word e_res2[10][10]; // Reserved words
    dword e_lfanew; // File address of new exe header
    byte e_program[64]; // Actual DOS program
};




ulonglong __fastcall FUN_00401040(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_004011a0(undefined4 param_1);
undefined8 __fastcall FUN_00401360(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_00401470(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_004014b0(undefined4 param_1);
void __fastcall FUN_00401530(undefined4 param_1,undefined4 param_2);
void FUN_00401560(void);
undefined8 __fastcall FUN_004015b0(void *param_1,undefined4 param_2);
undefined8 __fastcall FUN_00401610(void *param_1,undefined4 param_2);
undefined8 __fastcall FUN_00401660(void *param_1,undefined4 param_2);
undefined8 __fastcall FUN_004016c0(undefined4 param_1,undefined4 param_2);
undefined * __fastcall FUN_00401720(undefined4 param_1,ushort param_2);
undefined8 __fastcall FUN_00401760(void *param_1,undefined4 param_2);
void FUN_004017f0(void);
void FUN_00401930(void);
void FUN_004019d0(void);
longlong __fastcall FUN_00401a10(undefined4 param_1,uint param_2);
bool __fastcall FUN_00401ce0(undefined4 param_1,char *param_2);
undefined8 __fastcall FUN_00401d90(undefined4 param_1,undefined4 param_2);
undefined1 __fastcall FUN_00401dc0(undefined4 param_1,undefined4 param_2);
undefined1 __fastcall FUN_00401ea0(undefined4 param_1,int param_2);
void FUN_00401fb0(void);
ulonglong __fastcall FUN_00402140(undefined4 param_1,uint param_2);
void __fastcall FUN_00402c80(undefined4 param_1,undefined4 *param_2);
undefined8 __fastcall FUN_004039e0(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_00403ec0(undefined4 param_1,undefined4 param_2);
uint __fastcall FUN_00404510(undefined4 param_1,byte *param_2,uint param_3);
ulonglong __fastcall FUN_00404c40(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00404e80(undefined4 param_1,int param_2);
void __fastcall FUN_00404ff0(undefined4 param_1,int param_2);
void __fastcall FUN_004050c0(undefined4 param_1,uint param_2);
undefined8 __fastcall FUN_004051d0(undefined4 param_1,undefined4 param_2);
void FUN_004052b0(void);
longlong __fastcall FUN_00405680(undefined4 param_1,uint param_2);
void __fastcall FUN_00405780(undefined4 param_1);
void __fastcall FUN_00405b60(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00405b90(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00405d10(undefined4 param_1,int param_2);
void __fastcall FUN_00405e80(undefined4 param_1);
void __fastcall FUN_00405f10(undefined2 *param_1);
void __fastcall FUN_00406730(undefined4 param_1);
void __fastcall FUN_004067a0(undefined4 param_1);
void __fastcall FUN_00406830(undefined4 param_1);
undefined8 __fastcall FUN_00406e40(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00406ed0(undefined4 param_1,undefined4 param_2);
void FUN_004076d0(void);
void FUN_00407960(void);
undefined4 __fastcall FUN_00407ab0(undefined4 param_1,void *param_2);
void __fastcall FUN_00409000(undefined4 param_1,int param_2);
void __fastcall FUN_00409220(undefined4 param_1,uint param_2);
uint __fastcall FUN_00409840(undefined4 param_1,uint param_2);
undefined8 __fastcall FUN_00409ed0(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0040a450(undefined4 param_1,int param_2);
void __fastcall FUN_0040a650(undefined4 param_1,uint param_2);
uint __fastcall FUN_0040ad10(undefined4 param_1,uint param_2);
ulonglong __fastcall FUN_0040b000(undefined4 param_1,undefined4 param_2);
int __fastcall FUN_0040b170(undefined4 param_1,uint param_2);
void __fastcall FUN_0040ba60(undefined4 param_1);
void __fastcall FUN_0040c120(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0040c130(undefined4 param_1,undefined4 param_2);
void FUN_0040c250(void);
undefined8 __fastcall FUN_0040c320(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_0040c3b0(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_0040c4b4(undefined4 param_1,undefined4 param_2);
void FUN_0040c530(void);
undefined4 __fastcall FUN_0040c540(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_0040c588(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_0040c5ac(undefined4 param_1,undefined4 param_2);
ulonglong __fastcall FUN_0040c5fe(undefined4 param_1,undefined4 param_2);
undefined4 __fastcall FUN_0040c611(undefined4 param_1,uint param_2);
undefined4 __fastcall FUN_0040c630(undefined4 param_1,uint param_2);
longlong __fastcall FUN_0040c654(undefined4 param_1,uint param_2);
undefined8 __fastcall FUN_0040c68c(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_0040c6bc(undefined4 param_1,undefined4 param_2);
longlong __fastcall FUN_0040c704(undefined4 param_1,uint param_2);
undefined4 __fastcall FUN_0040c748(undefined4 param_1,int param_2);
longlong __fastcall FUN_0040c7f8(undefined4 param_1,uint param_2);
void __cdecl FUN_0040c92c(byte *param_1);
void __thiscall FUN_0040c960(void *this,undefined4 param_1,byte *param_2);
void FUN_0040c990(void);
void FUN_0040c9c0(void);
void FUN_0040c9f0(void);
void __fastcall FUN_0040c9f4(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0040ca4c(undefined4 param_1,undefined4 param_2);
void FUN_0040ca70(void);
undefined8 __fastcall FUN_0040cb80(undefined4 param_1,undefined4 param_2);
undefined4 __fastcall FUN_0040cbc4(undefined4 param_1,int param_2);
uint __fastcall FUN_0040cbdc(undefined4 param_1,int param_2);
longlong __fastcall thunk_FUN_004267c0(undefined4 param_1,uint param_2);
ulonglong __fastcall FUN_0040cc90(undefined4 param_1,undefined4 param_2);
undefined8 FUN_0040ccad(void);
double __fastcall FUN_0040cce6(uint param_1,uint param_2);
double __fastcall FUN_0040ce9d(uint param_1,uint param_2);
uint __fastcall FUN_0040d040(undefined4 param_1,uint *param_2);
void __fastcall FUN_0040d0f0(uint param_1,char *param_2);
void __fastcall FUN_0040d128(undefined4 param_1,char *param_2);
void __fastcall FUN_0040d1f0(undefined4 param_1,int *param_2);
void __fastcall FUN_0040d204(char *param_1,byte *param_2,byte *param_3);
undefined8 __fastcall FUN_0040d3b0(undefined4 param_1,undefined4 param_2);
void FUN_0040d400(void);
int __fastcall FUN_0040d440(int param_1,int param_2);
int __fastcall FUN_0040d560(int param_1,int param_2);
int __fastcall FUN_0040d660(undefined4 param_1,uint param_2);
void FUN_0040d8d0(void);
undefined8 __fastcall FUN_0040d960(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall thunk_FUN_0042ab20(undefined4 param_1,undefined4 param_2);
byte * __fastcall FUN_0040d9c0(undefined4 param_1,undefined4 param_2);
uint __fastcall FUN_0040da70(undefined4 param_1,byte *param_2);
undefined4 __thiscall FUN_0040dbac(void *this,undefined4 param_1,int param_2);
undefined4 __fastcall FUN_0040dc90(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0040dcd4(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0040dde0(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0040de30(undefined4 param_1,undefined4 param_2);
undefined1 * FUN_0040de70(void);
undefined8 __fastcall FUN_0040def0(undefined4 param_1,undefined4 param_2);
DWORD __fastcall FUN_0040dfe0(undefined4 param_1,uint param_2);
undefined8 __fastcall FUN_0040e068(undefined4 param_1,undefined4 param_2);
longlong __fastcall FUN_0040e0d8(undefined4 param_1,uint param_2);
LPSTR __fastcall FUN_0040e110(undefined4 param_1,undefined4 param_2);
LPSTR __fastcall FUN_0040e170(undefined4 param_1,char *param_2);
uint __fastcall FUN_0040e1d0(int *param_1,uint param_2);
undefined4 __fastcall FUN_0040e3f0(undefined4 param_1,undefined1 param_2);
int __fastcall thunk_FUN_0042b340(undefined4 param_1,byte *param_2);
longlong __fastcall thunk_FUN_0042b5f0(undefined4 param_1,uint param_2);
undefined4 __fastcall FUN_0040e420(int *param_1,uint param_2);
undefined4 __fastcall FUN_0040e630(undefined4 param_1,int *param_2);
void FUN_0040e670(void);
undefined4 __fastcall FUN_0040e688(undefined4 param_1,uint param_2);
longlong __fastcall FUN_0040e800(undefined4 param_1,LPCSTR param_2);
undefined8 __fastcall FUN_0040e840(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_0040e8c0(undefined4 param_1,byte *param_2);
void __fastcall FUN_0040e990(undefined4 param_1,int param_2);
undefined4 FUN_0040e9d0(void);
void FUN_0040e9e0(void);
void __fastcall FUN_0040eae0(undefined4 param_1,undefined4 param_2);
void FUN_0040eb30(void);
void FUN_0040ec2e(void);
uint FUN_0040ec84(void);
uint FUN_0040ecaf(void);
int __cdecl FUN_0040ece6(int param_1);
undefined4 __fastcall FUN_0040ed9b(undefined4 param_1,int param_2);
void FUN_0040edac(void);
void thunk_FUN_0040eedf(void);
void FUN_0040eedf(void);
undefined4 FUN_0040eeea(void);
undefined8 __fastcall FUN_0040ef44(uint param_1,uint param_2);
double __fastcall FUN_0040ef7c(uint param_1,uint param_2);
double __fastcall FUN_0040f182(undefined4 param_1,undefined4 param_2);
longlong __fastcall FUN_0040f1c8(undefined4 param_1,uint param_2);
undefined8 __fastcall FUN_0040f240(undefined4 param_1,undefined4 param_2);
undefined1 __fastcall FUN_0040f2a0(undefined4 param_1,undefined1 param_2);
undefined4 __fastcall FUN_0040f2c0(undefined4 param_1,int param_2);
void FUN_0040fa80(void);
void __fastcall FUN_0040fb40(undefined4 param_1);
void FUN_0040fe90(void);
void FUN_0040ffa0(void);
void __fastcall FUN_004100e0(undefined4 param_1,int param_2);
void FUN_00410150(void);
void __fastcall FUN_004101d0(undefined4 param_1);
void FUN_004104c0(void);
longlong __fastcall FUN_00410690(undefined4 param_1,uint param_2);
void FUN_00410a30(void);
void FUN_00411050(void);
byte __fastcall FUN_004111a0(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_00411570(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00411a30(undefined4 param_1,byte param_2);
void __fastcall FUN_00411bb0(undefined4 param_1,byte param_2);
void __fastcall FUN_00411fc0(undefined4 param_1,undefined4 param_2);
void FUN_00412390(void);
void FUN_004124e0(void);
undefined8 __fastcall FUN_00412c30(undefined4 param_1,undefined4 param_2);
longlong __fastcall FUN_00412f70(byte *param_1,uint param_2);
void __fastcall FUN_00413230(undefined4 param_1,byte param_2);
void FUN_004133c0(void);
undefined8 __fastcall FUN_00413530(undefined4 param_1,undefined4 param_2);
void FUN_004136a0(void);
void FUN_004137a0(void);
void FUN_00413920(void);
void FUN_00413a60(void);
void FUN_00413c80(void);
void FUN_00413ea0(void);
void FUN_00414590(void);
uint __fastcall FUN_00414630(byte param_1,uint param_2);
uint __fastcall FUN_00414c20(undefined4 param_1,uint param_2);
int __fastcall FUN_00415100(char param_1,uint param_2);
void FUN_004156b0(void);
void FUN_00415700(void);
void __fastcall FUN_00415ab0(undefined4 param_1,byte param_2);
undefined1 __fastcall FUN_00416390(undefined4 param_1,undefined1 param_2);
undefined8 __fastcall FUN_004163b0(undefined4 param_1,int param_2);
void FUN_00416bc0(void);
void FUN_00416cb0(void);
void FUN_00416d40(void);
void FUN_00416e60(void);
void FUN_00417410(void);
void __fastcall FUN_00417750(undefined4 param_1);
void FUN_00417d30(void);
void FUN_00417e40(void);
void __fastcall FUN_00418010(undefined4 param_1,int param_2);
void __fastcall FUN_00418080(undefined4 param_1,int param_2);
void __fastcall FUN_00418200(undefined4 param_1,byte param_2);
longlong __fastcall FUN_00418290(undefined4 param_1,uint param_2);
void FUN_00418610(void);
void __fastcall FUN_004187a0(undefined4 param_1);
void FUN_00418b90(void);
void __fastcall FUN_00418d50(undefined4 param_1);
void __fastcall FUN_00418fc0(uint param_1,char param_2);
void FUN_00419650(void);
longlong __fastcall FUN_004196c0(undefined4 param_1,uint param_2);
void FUN_00419e00(void);
undefined8 __fastcall FUN_00419fc0(undefined4 param_1,undefined4 param_2);
void FUN_0041a1b0(void);
undefined4 __fastcall FUN_0041c550(undefined4 param_1,int param_2);
undefined8 __fastcall FUN_0041c870(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0041d390(undefined4 param_1,byte param_2);
void __fastcall FUN_0041d940(undefined4 param_1,byte param_2);
void __fastcall FUN_0041e3d0(undefined4 param_1,int param_2);
void __fastcall FUN_0041e740(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0041e810(undefined4 param_1,undefined4 param_2);
void FUN_0041e850(void);
void __fastcall FUN_00420c20(undefined4 param_1,undefined4 param_2);
ulonglong __fastcall FUN_00421150(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_004219b0(undefined4 param_1,byte param_2);
void FUN_00421ab0(void);
void FUN_00421be0(void);
void FUN_00422100(void);
uint __fastcall FUN_004221c0(byte param_1,uint param_2);
uint __fastcall FUN_00422890(undefined4 param_1,uint param_2);
int __fastcall FUN_00422d00(char param_1,uint param_2);
void FUN_00423250(void);
void FUN_004232a0(void);
void __fastcall FUN_00423650(undefined4 param_1,byte param_2);
void FUN_00423f00(void);
void FUN_00424100(void);
undefined4 __fastcall FUN_004243a0(undefined4 param_1,DWORD *param_2);
undefined4 __fastcall FUN_004243f0(undefined4 param_1,DWORD param_2);
DWORD __fastcall FUN_00424420(undefined4 param_1,undefined4 param_2);
undefined4 __fastcall FUN_004244f8(undefined4 param_1,undefined4 param_2);
DWORD __fastcall FUN_00424560(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_004245d0(undefined4 param_1,char *param_2);
longlong __fastcall FUN_00424600(undefined4 param_1,uint param_2);
void __fastcall FUN_00424620(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_00424640(undefined4 param_1,undefined4 param_2);
void entry(void);
int FUN_00424720(void);
undefined4 FUN_0042472c(void);
void FUN_00424734(void);
undefined4 __fastcall FUN_00424738(undefined4 param_1,undefined4 param_2);
void FUN_00424954(void);
void __fastcall FUN_004249ac(undefined4 param_1,undefined4 param_2);
void FUN_00424a04(void);
undefined4 FUN_00424a50(void);
void __fastcall FUN_00424a78(undefined4 param_1,undefined4 param_2);
undefined4 __fastcall FUN_00424ae8(undefined4 param_1,undefined4 param_2);
undefined4 __fastcall FUN_00424af4(undefined4 param_1,undefined4 param_2);
void FUN_00424aff(void);
void __fastcall FUN_00424b00(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00424b24(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00424b48(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00424b68(undefined4 param_1);
uint __fastcall FUN_00424b80(undefined4 param_1,uint param_2);
undefined8 __fastcall FUN_00424bd0(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00424c0c(undefined4 param_1,char *param_2);
undefined4 __fastcall FUN_00424c64(undefined4 param_1,undefined4 param_2,undefined4 *param_3);
void __fastcall FUN_00425048(undefined4 param_1);
void __fastcall FUN_00425080(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_004250b0(undefined4 param_1,undefined4 param_2);
undefined4 __fastcall FUN_00425120(undefined *param_1,byte *param_2);
byte * __fastcall FUN_004254c8(undefined4 param_1,int *param_2);
void __fastcall FUN_00425614(undefined4 param_1,int param_2);
void FUN_0042567c(void);
void FUN_004256a0(void);
void __fastcall FUN_0042570c(undefined4 param_1,char *param_2);
void __fastcall FUN_00425770(undefined4 param_1,uint param_2);
void __fastcall FUN_0042586c(undefined4 param_1);
void FUN_00425898(void);
void __fastcall FUN_004258dc(undefined *param_1);
ulonglong __fastcall FUN_00425940(undefined4 param_1,int *param_2);
void FUN_00425f54(void);
void __fastcall FUN_00425f94(undefined4 param_1,byte *param_2);
undefined4 FUN_00425fc4(void);
void FUN_00426090(void);
void FUN_0042609c(void);
void __fastcall FUN_004260ec(undefined4 param_1,byte param_2);
uint * FUN_00426140(void);
void FUN_004261f0(void);
undefined8 __fastcall FUN_00426320(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_004263e4(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_00426460(undefined4 param_1,undefined4 param_2);
DWORD __fastcall FUN_00426580(undefined4 param_1,uint param_2);
undefined8 __fastcall FUN_004265e0(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00426670(uint param_1,char *param_2);
int FUN_0042670c(void);
void FUN_00426718(void);
undefined8 __fastcall FUN_00426788(undefined4 param_1,undefined4 param_2);
longlong __fastcall FUN_004267c0(undefined4 param_1,uint param_2);
undefined8 __fastcall FUN_004268f0(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_004268f8(undefined4 param_1,undefined4 param_2);
undefined8 FUN_00426936(void);
longlong FUN_0042693b(void);
longlong FUN_00426947(void);
longlong __fastcall FUN_00426953(undefined4 param_1,undefined4 param_2);
int __fastcall FUN_004269a0(undefined4 param_1,uint param_2);
undefined4 __fastcall FUN_004269d0(undefined4 param_1,char *param_2);
int __fastcall FUN_004269f0(undefined4 param_1,int param_2);
undefined8 __fastcall FUN_00426a50(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_00426a90(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00426ac0(undefined4 param_1,char *param_2);
undefined4 FUN_00426ae0(void);
byte * __fastcall FUN_00426b10(undefined4 param_1,byte *param_2);
void __fastcall FUN_00426b90(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00426ba0(undefined4 param_1,undefined4 param_2);
void FUN_00426bf0(void);
undefined8 __fastcall FUN_00426d00(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_00426d40(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00426d60(undefined4 param_1,undefined4 param_2);
void FUN_00426e40(void);
void __fastcall FUN_00426e80(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00426ee0(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00426f40(undefined4 param_1,undefined1 param_2);
void __fastcall FUN_00427080(undefined4 param_1,undefined4 *param_2);
void __fastcall FUN_00427220(undefined4 param_1,undefined1 param_2);
void FUN_00427280(void);
void __fastcall FUN_004272a0(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00427300(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_00427410(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_00427660(undefined4 param_1,int param_2);
void __fastcall FUN_00427700(undefined4 param_1,int param_2);
void FUN_00427740(void);
undefined8 __fastcall FUN_004277a0(uint param_1,undefined4 param_2);
void __fastcall FUN_00427800(uint param_1,undefined4 param_2);
undefined8 __fastcall FUN_004278b0(undefined4 param_1,undefined4 param_2);
void FUN_004279c0(void);
undefined8 __fastcall FUN_00427ba0(undefined4 param_1,undefined4 param_2);
void FUN_00427db0(void);
void __fastcall FUN_00427e20(undefined4 param_1,int param_2);
void FUN_00427fc0(void);
void FUN_00428110(void);
void FUN_00428450(void);
undefined8 __fastcall FUN_00428620(undefined4 param_1,int param_2);
void FUN_004288e0(void);
void __fastcall FUN_00428970(undefined4 param_1);
void FUN_00428b20(void);
void __fastcall FUN_00428c60(undefined4 param_1,byte param_2);
void FUN_00428d70(void);
undefined8 __fastcall FUN_00428dd0(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_004291d0(undefined4 param_1,undefined4 param_2);
ulonglong __fastcall FUN_00429330(undefined4 param_1,uint param_2);
void FUN_004299c0(void);
void __fastcall FUN_00429b20(undefined4 param_1,byte param_2);
void FUN_00429eb0(void);
ulonglong __fastcall FUN_0042a060(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_0042a8a0(undefined4 param_1,uint param_2);
void __fastcall FUN_0042a980(uint param_1,uint param_2);
undefined4 __fastcall FUN_0042aa50(undefined4 param_1,undefined4 param_2);
uint __fastcall FUN_0042aaa0(undefined4 param_1,byte *param_2);
undefined8 __fastcall FUN_0042ab20(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0042ab70(undefined4 param_1,undefined4 param_2);
void FUN_0042abd0(void);
void __fastcall FUN_0042ac04(undefined4 param_1,undefined4 param_2,undefined4 param_3,uint param_4,undefined4 param_5,undefined1 param_6);
int __fastcall FUN_0042ac2c(undefined4 param_1,uint param_2);
void __fastcall FUN_0042ae40(undefined4 param_1);
undefined8 __fastcall FUN_0042ae80(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_0042af48(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_0042af78(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_0042b040(undefined4 param_1,undefined4 param_2);
longlong __fastcall FUN_0042b0b8(undefined4 param_1,uint param_2);
undefined8 __fastcall FUN_0042b174(undefined4 param_1,undefined4 param_2);
longlong __fastcall FUN_0042b188(undefined4 param_1,uint param_2);
undefined4 FUN_0042b1f0(void);
undefined8 __fastcall FUN_0042b20c(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_0042b238(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0042b250(undefined4 param_1,LPWORD param_2);
void __fastcall FUN_0042b278(undefined4 param_1,WORD param_2);
void __fastcall FUN_0042b2a8(undefined4 param_1,undefined1 *param_2);
undefined4 __fastcall FUN_0042b2e4(undefined4 param_1,uint param_2);
int __fastcall FUN_0042b340(undefined4 param_1,byte *param_2);
undefined4 * __fastcall FUN_0042b380(undefined4 param_1,uint param_2);
void __fastcall FUN_0042b420(undefined4 param_1);
DWORD __fastcall FUN_0042b4b0(undefined4 param_1,LPVOID param_2);
void __fastcall FUN_0042b540(uint param_1,uint param_2);
void __fastcall FUN_0042b577(uint param_1,undefined4 param_2);
longlong __fastcall FUN_0042b5f0(undefined4 param_1,uint param_2);
DWORD __fastcall FUN_0042b630(undefined4 param_1,LPCVOID param_2);
uint FUN_0042b750(void);
undefined8 __fastcall FUN_0042b870(undefined4 param_1,undefined4 param_2);
char * FUN_0042b8c0(void);
uint __cdecl FUN_0042b9d8(int param_1,uint param_2,ushort param_3,undefined4 param_4,uint param_5,uint param_6);
void __fdivp_sti_st(void);
void __fdivrp_sti_st(void);
undefined4 __adj_fdiv_m32(uint param_1);
undefined4 __adj_fdiv_m64(undefined4 param_1,uint param_2);
undefined4 __adj_fdivr_m32(uint param_1);
undefined4 FUN_0042c0a8(undefined4 param_1,uint param_2);
undefined8 __fastcall FUN_0042c0f4(undefined4 param_1,undefined4 param_2);
void FUN_0042c120(void);
void FUN_0042c170(void);
void FUN_0042c1b0(void);
undefined8 __fastcall FUN_0042c1e0(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_0042c274(undefined4 param_1,undefined4 param_2);
void FUN_0042c31c(void);
uint __fastcall FUN_0042c348(undefined4 param_1,HANDLE param_2);
undefined8 __fastcall FUN_0042c394(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_0042c3fc(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0042c540(undefined4 param_1,undefined4 *param_2);
void __fastcall FUN_0042c574(undefined4 param_1,byte *param_2);
void FUN_0042c5d0(void);
longlong __fastcall FUN_0042c6c8(undefined4 param_1,uint param_2);
uint __fastcall FUN_0042c720(undefined4 param_1,uint param_2);
undefined4 __fastcall FUN_0042c780(undefined4 param_1,undefined4 param_2);
int FUN_0042c7ac(void);
undefined8 __fastcall FUN_0042c7c0(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_0042c830(undefined4 param_1,undefined4 param_2);
void FUN_0042c9e0(void);
undefined8 __fastcall FUN_0042cc74(undefined4 param_1,undefined4 param_2);
void FUN_0042ce1c(void);
void FUN_0042ce80(void);
undefined8 __fastcall FUN_0042cf08(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall FUN_0042cf70(undefined4 param_1,undefined4 param_2);
longlong __fastcall FUN_0042cfd0(undefined4 param_1,uint param_2);
void FUN_0042d024(void);
void FUN_0042d0ac(void);
DWORD __fastcall FUN_0042d240(undefined4 param_1,LPWSTR param_2);
undefined8 __fastcall FUN_0042d2e0(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0042d310(undefined4 param_1,int *param_2);
void FUN_0042d380(void);
void __fastcall FUN_0042d3bc(undefined4 param_1,undefined4 param_2);
void FUN_0042d3e0(void);
void __fastcall FUN_0042d3f0(undefined4 param_1,undefined4 param_2);
char * __fastcall FUN_0042d430(undefined4 param_1,char *param_2);
undefined4 __fastcall FUN_0042d47c(undefined4 param_1,char *param_2);
void __fastcall FUN_0042d4a0(undefined4 param_1);
char * __fastcall FUN_0042d4c0(undefined4 param_1,char *param_2);
char * __fastcall FUN_0042d5b0(undefined4 param_1,char *param_2);
undefined8 __fastcall FUN_0042d640(undefined4 param_1,undefined4 param_2);
void FUN_0042d690(void);
void FUN_0042d730(void);
longlong __fastcall FUN_0042d740(undefined4 param_1,uint param_2);
void __fastcall FUN_0042d780(undefined4 param_1,char *param_2);
void __fastcall FUN_0042d7e0(undefined4 param_1,undefined4 *param_2);
longlong __fastcall FUN_0042d830(undefined4 param_1,uint param_2);
undefined8 __fastcall FUN_0042d86c(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0042d8cc(undefined4 param_1);
undefined8 __fastcall FUN_0042d900(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0042db00(undefined4 param_1,undefined4 param_2);
longlong __fastcall FUN_0042db60(undefined4 param_1,uint param_2);
undefined8 __fastcall FUN_0042dbb0(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0042dc8e(undefined4 param_1,uint *param_2);
void __fastcall FUN_0042dd69(undefined4 param_1,uint param_2);
int * __fastcall FUN_0042ddc0(undefined4 param_1,int param_2);
longlong __fastcall FUN_0042de40(undefined4 param_1,uint param_2);
int __fastcall FUN_0042de7c(undefined4 param_1,uint param_2);
undefined4 __fastcall FUN_0042df74(undefined4 param_1,int param_2);
undefined8 __fastcall FUN_0042dfc0(undefined4 param_1,undefined4 param_2);
undefined4 __fastcall FUN_0042e288(undefined4 param_1,int *param_2);
undefined8 __fastcall FUN_0042e2c0(undefined4 param_1,undefined4 param_2);
uint * __fastcall FUN_0042e314(uint *param_1,uint param_2);
void __fastcall FUN_0042e5bc(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0042e620(undefined4 param_1,int *param_2);
byte * __fastcall FUN_0042e64c(undefined4 param_1,byte *param_2);
char * __fastcall FUN_0042e764(undefined4 param_1,int param_2);
void __fastcall FUN_0042e960(undefined4 param_1);
void FUN_0042e9be(void);
char * __fastcall FUN_0042ea01(undefined4 param_1,int param_2);
void __fastcall FUN_0042ea55(undefined4 param_1,char *param_2);
ulonglong __fastcall FUN_0042eb4d(undefined4 param_1,int *param_2);
void __fastcall FUN_0042ed30(undefined4 param_1,undefined4 param_2);
undefined4 __fastcall FUN_0042ee74(undefined4 param_1,int param_2);
void __fastcall FUN_0042eed8(undefined4 param_1,undefined4 param_2);
void __fastcall FUN_0042ef80(undefined4 param_1);
undefined8 __fastcall FUN_0042efc0(undefined4 param_1,undefined4 param_2);
undefined4 * __fastcall FUN_0042efe0(undefined4 param_1,undefined4 *param_2);
undefined4 __fastcall FUN_0042f010(undefined4 param_1,undefined2 param_2);
undefined8 __fastcall FUN_0042f1f9(uint param_1,uint param_2);
void __fastcall FUN_0042f490(undefined4 param_1,byte *param_2);
void FUN_0042f4d0(void);
int __fastcall FUN_0042f4f0(undefined4 param_1,byte *param_2);
int FUN_0042f550(void);
int * FUN_0042f560(void);
undefined4 __fastcall FUN_0042f59c(uint *param_1,int *param_2);
int __fastcall FUN_0042f760(undefined4 param_1,ushort *param_2);
undefined8 __fastcall FUN_0042f820(undefined4 param_1,undefined4 param_2);
undefined4 FUN_0042f870(int param_1);
void FUN_0042f8b0(void);
void __fastcall FUN_0042f8b4(undefined4 param_1,uint *param_2);
void __fastcall FUN_0042f93b(undefined4 param_1,uint param_2);
void __fastcall FUN_0042f995(undefined4 param_1,uint param_2);
void __fastcall FUN_0042f9f2(undefined4 param_1,uint param_2);
void __fastcall FUN_0042fa4b(undefined4 param_1,int *param_2);
void FUN_0042fcc5(void);
void FUN_0042fcdb(void);
void FUN_0042fcf2(void);
void __cdecl FUN_0042fd0a(int param_1);
void __fastcall FUN_0042fe28(int param_1,char *param_2,char *param_3);
void __fastcall FUN_00430047(int param_1,undefined4 *param_2,undefined4 *param_3);
undefined4 __fastcall FUN_004303a7(uint param_1,undefined4 *param_2);
undefined8 __fastcall FUN_0043053b(uint param_1);
undefined4 FUN_00430630(void);
void FUN_0043063c(void);
void FUN_00430644(void);
void __fastcall FUN_00430cd8(undefined4 param_1,int param_2);
ulonglong __fastcall FUN_00430d9e(uint param_1,uint param_2);
void __fastcall FUN_00430eb4(undefined4 param_1,int param_2);
longlong __fastcall FUN_00430f54(uint param_1,uint param_2);
longlong __fastcall FUN_0043110f(undefined4 param_1,uint param_2);
int FUN_004311b5(void);
void __fastcall FUN_00431224(undefined4 param_1,undefined4 *param_2);
void __fastcall FUN_0043126c(undefined4 param_1,int param_2);
undefined8 __fastcall FUN_004312f0(uint param_1,uint param_2);
void __fastcall FUN_00431500(undefined4 param_1,undefined8 *param_2);
void __fastcall FUN_00431562(undefined4 param_1,uint param_2);
void FUN_004315b0(void);
void __fastcall FUN_004315c0(undefined4 param_1,uint *param_2);
void __cdecl FUN_004316a0(undefined4 *param_1);
void __fastcall FUN_004318d8(undefined4 param_1,undefined4 param_2);

