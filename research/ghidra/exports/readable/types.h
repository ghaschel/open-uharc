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

typedef struct _OVERLAPPED _OVERLAPPED, *P_OVERLAPPED;

typedef ulong ULONG_PTR;

typedef union _union_518 _union_518, *P_union_518;

typedef void *HANDLE;

typedef struct _struct_519 _struct_519, *P_struct_519;

typedef void *PVOID;

typedef ulong DWORD;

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

typedef struct _SYSTEMTIME _SYSTEMTIME, *P_SYSTEMTIME;

typedef ushort WORD;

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

typedef struct _TIME_ZONE_INFORMATION _TIME_ZONE_INFORMATION, *P_TIME_ZONE_INFORMATION;

typedef long LONG;

typedef wchar_t WCHAR;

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

typedef struct _WIN32_FIND_DATAA _WIN32_FIND_DATAA, *P_WIN32_FIND_DATAA;

typedef struct _FILETIME _FILETIME, *P_FILETIME;

typedef struct _FILETIME FILETIME;

typedef char CHAR;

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

struct _FILETIME {
    DWORD dwLowDateTime;
    DWORD dwHighDateTime;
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

typedef struct _SECURITY_ATTRIBUTES _SECURITY_ATTRIBUTES, *P_SECURITY_ATTRIBUTES;

typedef struct _SECURITY_ATTRIBUTES *LPSECURITY_ATTRIBUTES;

typedef void *LPVOID;

typedef int BOOL;

struct _SECURITY_ATTRIBUTES {
    DWORD nLength;
    LPVOID lpSecurityDescriptor;
    BOOL bInheritHandle;
};

typedef struct _MEMORYSTATUS *LPMEMORYSTATUS;

typedef DWORD (*PTHREAD_START_ROUTINE)(LPVOID);

typedef struct _EXCEPTION_POINTERS _EXCEPTION_POINTERS, *P_EXCEPTION_POINTERS;

typedef LONG (*PTOP_LEVEL_EXCEPTION_FILTER)(struct _EXCEPTION_POINTERS *);

typedef PTOP_LEVEL_EXCEPTION_FILTER LPTOP_LEVEL_EXCEPTION_FILTER;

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

typedef struct _TIME_ZONE_INFORMATION *LPTIME_ZONE_INFORMATION;

typedef PTHREAD_START_ROUTINE LPTHREAD_START_ROUTINE;

typedef struct _OVERLAPPED *LPOVERLAPPED;

typedef struct _WIN32_FIND_DATAA *LPWIN32_FIND_DATAA;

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

typedef struct _SYSTEMTIME *LPSYSTEMTIME;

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

typedef WCHAR *LPWSTR;

typedef WCHAR *LPCWSTR;

typedef CHAR *LPSTR;

typedef CHAR *LPCSTR;

typedef struct _MEMORY_BASIC_INFORMATION *PMEMORY_BASIC_INFORMATION;

typedef LONG *PLONG;

typedef CHAR *LPCH;

typedef short SHORT;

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

typedef DWORD *LPDWORD;

typedef struct HINSTANCE__ HINSTANCE__, *PHINSTANCE__;

typedef struct HINSTANCE__ *HINSTANCE;

struct HINSTANCE__ {
    int unused;
};

typedef HINSTANCE HMODULE;

typedef struct _FILETIME *LPFILETIME;

typedef int (*FARPROC)(void);

typedef WORD *LPWORD;

typedef BOOL *LPBOOL;

typedef void *LPCVOID;

typedef struct IMAGE_OPTIONAL_HEADER32 IMAGE_OPTIONAL_HEADER32, *PIMAGE_OPTIONAL_HEADER32;

typedef struct IMAGE_DATA_DIRECTORY IMAGE_DATA_DIRECTORY, *PIMAGE_DATA_DIRECTORY;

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

struct IMAGE_DATA_DIRECTORY {
    ImageBaseOffset32 VirtualAddress;
    dword Size;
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

struct _WINDOW_BUFFER_SIZE_RECORD {
    COORD dwSize;
};

typedef struct _MOUSE_EVENT_RECORD _MOUSE_EVENT_RECORD, *P_MOUSE_EVENT_RECORD;

struct _MOUSE_EVENT_RECORD {
    COORD dwMousePosition;
    DWORD dwButtonState;
    DWORD dwControlKeyState;
    DWORD dwEventFlags;
};

typedef struct _CONSOLE_SCREEN_BUFFER_INFO _CONSOLE_SCREEN_BUFFER_INFO, *P_CONSOLE_SCREEN_BUFFER_INFO;

struct _CONSOLE_SCREEN_BUFFER_INFO {
    COORD dwSize;
    COORD dwCursorPosition;
    WORD wAttributes;
    SMALL_RECT srWindow;
    COORD dwMaximumWindowSize;
};

typedef struct _KEY_EVENT_RECORD _KEY_EVENT_RECORD, *P_KEY_EVENT_RECORD;

typedef struct _KEY_EVENT_RECORD KEY_EVENT_RECORD;

typedef union _union_955 _union_955, *P_union_955;

union _union_955 {
    WCHAR UnicodeChar;
    CHAR AsciiChar;
};

struct _KEY_EVENT_RECORD {
    BOOL bKeyDown;
    WORD wRepeatCount;
    WORD wVirtualKeyCode;
    WORD wVirtualScanCode;
    union _union_955 uChar;
    DWORD dwControlKeyState;
};

typedef struct _MENU_EVENT_RECORD _MENU_EVENT_RECORD, *P_MENU_EVENT_RECORD;

typedef struct _MENU_EVENT_RECORD MENU_EVENT_RECORD;

struct _MENU_EVENT_RECORD {
    UINT dwCommandId;
};

typedef union _union_961 _union_961, *P_union_961;

typedef struct _MOUSE_EVENT_RECORD MOUSE_EVENT_RECORD;

typedef struct _WINDOW_BUFFER_SIZE_RECORD WINDOW_BUFFER_SIZE_RECORD;

typedef struct _FOCUS_EVENT_RECORD _FOCUS_EVENT_RECORD, *P_FOCUS_EVENT_RECORD;

typedef struct _FOCUS_EVENT_RECORD FOCUS_EVENT_RECORD;

union _union_961 {
    KEY_EVENT_RECORD KeyEvent;
    MOUSE_EVENT_RECORD MouseEvent;
    WINDOW_BUFFER_SIZE_RECORD WindowBufferSizeEvent;
    MENU_EVENT_RECORD MenuEvent;
    FOCUS_EVENT_RECORD FocusEvent;
};

struct _FOCUS_EVENT_RECORD {
    BOOL bSetFocus;
};

typedef struct _INPUT_RECORD _INPUT_RECORD, *P_INPUT_RECORD;

union _union_961 {
    KEY_EVENT_RECORD KeyEvent;
    MOUSE_EVENT_RECORD MouseEvent;
    WINDOW_BUFFER_SIZE_RECORD WindowBufferSizeEvent;
    MENU_EVENT_RECORD MenuEvent;
    FOCUS_EVENT_RECORD FocusEvent;
};

struct _INPUT_RECORD {
    WORD EventType;
    union _union_961 Event;
};

typedef struct _INPUT_RECORD *PINPUT_RECORD;

typedef struct _CONSOLE_SCREEN_BUFFER_INFO *PCONSOLE_SCREEN_BUFFER_INFO;

typedef BOOL (*PHANDLER_ROUTINE)(DWORD);

typedef char *va_list;




ulonglong __fastcall cli_read_confirmation_choice(undefined4 param_1,undefined4 param_2);
void __fastcall cli_report_error_and_exit(undefined4 param_1);
undefined8 __fastcall cli_release_resources_and_pause(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall cli_get_console_height(undefined4 param_1,undefined4 param_2);
void __fastcall cli_initialize_console(undefined4 param_1);
void __fastcall cli_restore_console_and_exit(undefined4 param_1,undefined4 param_2);
void cli_print_usage(void);
undefined8 __fastcall cli_format_file_attributes(void *param_1,undefined4 param_2);
undefined8 __fastcall cli_format_hours_minutes(void *param_1,undefined4 param_2);
undefined8 __fastcall cli_format_hours_minutes_seconds(void *param_1,undefined4 param_2);
undefined8 __fastcall cli_format_dos_date(undefined4 param_1,undefined4 param_2);
undefined * __fastcall cli_abbreviate_long_path(undefined4 param_1,ushort param_2);
undefined8 __fastcall cli_format_memory_size(void *param_1,undefined4 param_2);
void cli_measure_localized_label_widths(void);
void crypto_derive_password_state(void);
void crypto_reset_stream_state(void);
longlong __fastcall cli_prompt_and_confirm_password(undefined4 param_1,uint param_2);
bool __fastcall wildcard_match_case_insensitive(undefined4 param_1,char *param_2);
undefined8 __fastcall archive_match_attribute_masks(undefined4 param_1,undefined4 param_2);
undefined1 __fastcall archive_match_filesystem_exclusion_patterns(undefined4 param_1,undefined4 param_2);
undefined1 __fastcall archive_match_entry_pattern_list(undefined4 param_1,int param_2);
void archive_select_entries(void);
ulonglong __fastcall cli_parse_option(undefined4 param_1,uint param_2);
void __fastcall cli_parse_arguments_and_environment(undefined4 param_1,undefined4 *param_2);
undefined8 __fastcall archive_count_source_files(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall archive_collect_source_entries(undefined4 param_1,undefined4 param_2);
uint __fastcall archive_classify_source_content(undefined4 param_1,byte *param_2,uint param_3);
ulonglong __fastcall archive_build_source_file_list(undefined4 param_1,undefined4 param_2);
void __fastcall archive_sort_sources_by_class_and_name(undefined4 param_1,int param_2);
void __fastcall archive_sort_entries_by_name(undefined4 param_1,int param_2);
void __fastcall crc32_update_archive_state(undefined4 param_1,uint param_2);
undefined8 __fastcall archive_confirm_output_replacement(undefined4 param_1,undefined4 param_2);
void archive_create_output_and_header(void);
longlong __fastcall archive_find_sfx_payload_offset(undefined4 param_1,uint param_2);
void __fastcall archive_open_and_validate_header(undefined4 param_1);
void __fastcall archive_seek_payload_checked(undefined4 param_1,undefined4 param_2);
void __fastcall archive_finalize_and_close(undefined4 param_1,undefined4 param_2);
void __fastcall crypto_xor_stream(undefined4 param_1,int param_2);
void __fastcall archive_report_metadata_encode_error(undefined4 param_1);
void __fastcall archive_encode_metadata_tables(undefined2 *param_1);
void __fastcall archive_report_invalid_metadata(undefined4 param_1);
void __fastcall archive_report_metadata_decode_error(undefined4 param_1);
void __fastcall archive_decode_metadata_tables(undefined4 param_1);
undefined8 __fastcall cli_wait_listing_page(undefined4 param_1,undefined4 param_2);
void __fastcall cli_list_archive_entries(undefined4 param_1,undefined4 param_2);
void archive_prepare_extract_entry_path(void);
void archive_prepare_source_entry_path(void);
undefined4 __fastcall cli_report_codec_progress(undefined4 param_1,void *param_2);
void __fastcall filter_media_delta_encode(undefined4 param_1,int param_2);
void __fastcall filter_executable_encode(undefined4 param_1,uint param_2);
uint __fastcall archive_read_filtered_source_data(undefined4 param_1,uint param_2);
undefined8 __fastcall archive_encode_file_data(undefined4 param_1,undefined4 param_2);
void __fastcall filter_media_delta_decode(undefined4 param_1,int param_2);
void __fastcall filter_executable_decode(undefined4 param_1,uint param_2);
uint __fastcall archive_write_unfiltered_entry_data(undefined4 param_1,uint param_2);
ulonglong __fastcall filter_restore_bitplane_image_and_write(undefined4 param_1,undefined4 param_2);
int __fastcall archive_extract_data_callback(undefined4 param_1,uint param_2);
void __fastcall archive_decode_file_data(undefined4 param_1);
void __fastcall cli_start_operation_timer(undefined4 param_1,undefined4 param_2);
void __fastcall cli_print_elapsed_time(undefined4 param_1,undefined4 param_2);
void uharc_cli_main(void);
undefined8 __fastcall crt_kbhit(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_read_console_key_event(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_getch(undefined4 param_1,undefined4 param_2);
void crt_toupper_ascii(void);
undefined4 __fastcall crt_set_signal_handler_slot(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_get_signal_handler_slot(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_get_signal_auxiliary_slot(undefined4 param_1,undefined4 param_2);
ulonglong __fastcall crt_handle_ctrl_c_signal(undefined4 param_1,undefined4 param_2);
undefined4 __fastcall crt_dispatch_ctrl_c_signal_tail(undefined4 param_1,uint param_2);
undefined4 __fastcall crt_dispatch_ctrl_break_signal_tail(undefined4 param_1,uint param_2);
longlong __fastcall crt_has_console_signal_handlers(undefined4 param_1,uint param_2);
undefined8 __fastcall crt_install_console_control_handler(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_remove_console_control_handler(undefined4 param_1,undefined4 param_2);
longlong __fastcall crt_dispatch_floating_point_signal(undefined4 param_1,uint param_2);
undefined4 __fastcall crt_signal(undefined4 param_1,int param_2);
longlong __fastcall crt_raise(undefined4 param_1,uint param_2);
void __cdecl crt_cprintf(byte *param_1);
void __thiscall crt_sprintf(void *this,undefined4 param_1,byte *param_2);
void crt_printf(void);
void crt_fprintf(void);
void crt_noop_exit_hook(void);
void __fastcall crt_exit(undefined4 param_1,undefined4 param_2);
void __fastcall crt_immediate_exit(undefined4 param_1,undefined4 param_2);
void crt_free(void);
undefined8 __fastcall crt_fclose(undefined4 param_1,undefined4 param_2);
undefined4 __fastcall crt_close_stream_and_release_slot(undefined4 param_1,int param_2);
uint __fastcall crt_close_stream_internal(undefined4 param_1,int param_2);
longlong __fastcall crt_remove_file_thunk(undefined4 param_1,uint param_2);
ulonglong __fastcall crt_fflush(undefined4 param_1,undefined4 param_2);
undefined8 crt_uint32_to_double(void);
double __fastcall crt_double_add(uint param_1,uint param_2);
double __fastcall crt_double_multiply(uint param_1,uint param_2);
uint __fastcall crt_strcmp(undefined4 param_1,uint *param_2);
void __fastcall crt_copy_path_component(uint param_1,char *param_2);
void __fastcall crt_splitpath(undefined4 param_1,char *param_2);
void __fastcall crt_detect_path_separator(undefined4 param_1,int *param_2);
void __fastcall crt_makepath(char *param_1,byte *param_2,byte *param_3);
undefined8 __fastcall crt_atoi(undefined4 param_1,undefined4 param_2);
void codec_set_io_buffer_limit(void);
int __fastcall codec_decode_dispatch(int param_1,int param_2);
int __fastcall codec_encode_dispatch(int param_1,int param_2);
int __fastcall codec_allocate_state_and_io_buffers(undefined4 param_1,uint param_2);
void codec_release_state_and_io_buffers(void);
undefined8 __fastcall crt_getenv(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_strdup_thunk(undefined4 param_1,undefined4 param_2);
byte * __fastcall crt_strtok(undefined4 param_1,undefined4 param_2);
uint __fastcall crt_parse_fopen_mode(undefined4 param_1,byte *param_2);
undefined4 __thiscall crt_open_stream_with_flags(void *this,undefined4 param_1,int param_2);
undefined4 __fastcall crt_fsopen(undefined4 param_1,undefined4 param_2);
void __fastcall crt_fopen(undefined4 param_1,undefined4 param_2);
void __fastcall crt_dos_gettime(undefined4 param_1,undefined4 param_2);
void __fastcall crt_dos_getdate(undefined4 param_1,undefined4 param_2);
undefined1 * crt_fgets(void);
undefined8 __fastcall crt_malloc(undefined4 param_1,undefined4 param_2);
DWORD __fastcall crt_dos_findfirst(undefined4 param_1,uint param_2);
undefined8 __fastcall crt_dos_findnext(undefined4 param_1,undefined4 param_2);
longlong __fastcall crt_dos_findclose(undefined4 param_1,uint param_2);
LPSTR __fastcall crt_fullpath_into_buffer(undefined4 param_1,undefined4 param_2);
LPSTR __fastcall crt_fullpath(undefined4 param_1,char *param_2);
uint __fastcall crt_fread(int *param_1,uint param_2);
undefined4 __fastcall crt_memset(undefined4 param_1,undefined1 param_2);
int __fastcall crt_stricmp_thunk(undefined4 param_1,byte *param_2);
longlong __fastcall crt_access_thunk(undefined4 param_1,uint param_2);
undefined4 __fastcall crt_fwrite(int *param_1,uint param_2);
undefined4 __fastcall crt_seek_within_read_buffer(undefined4 param_1,int *param_2);
void crt_discard_read_buffer(void);
undefined4 __fastcall crt_fseek(undefined4 param_1,uint param_2);
longlong __fastcall crt_rename(undefined4 param_1,LPCSTR param_2);
undefined8 __fastcall codec_error_string(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_strstr(undefined4 param_1,byte *param_2);
void __fastcall codec_configure_progress_callback(undefined4 param_1,int param_2);
undefined4 codec_get_progress_boundaries(void);
void codec_begin_progress_reporting(void);
void __fastcall codec_finish_progress_reporting(undefined4 param_1,undefined4 param_2);
void codec_poll_progress(void);
void crt_float_to_double(void);
uint crt_uint32_to_float(void);
uint crt_int32_to_float(void);
int __cdecl crt_x87_float_result_epilogue(int param_1);
undefined4 __fastcall crt_float_multiply(undefined4 param_1,int param_2);
void crt_float_multiply_x87(void);
void crt_float_divide_dispatch(void);
void crt_float_divide_lazy_initialize(void);
undefined4 crt_initialize_float_dispatch(void);
undefined8 __fastcall crt_double_compare(uint param_1,uint param_2);
double __fastcall crt_double_divide(uint param_1,uint param_2);
double __fastcall crt_floor(undefined4 param_1,undefined4 param_2);
longlong __fastcall crt_double_to_uint32(undefined4 param_1,uint param_2);
undefined8 __fastcall crt_ftell(undefined4 param_1,undefined4 param_2);
undefined1 __fastcall alz_configure_before_init(undefined4 param_1,undefined1 param_2);
undefined4 __fastcall alz_initialize(undefined4 param_1,int param_2);
void alz_release(void);
void __fastcall alz_reset_block_model(undefined4 param_1);
void alz_rescale_fallback_context(void);
void alz_rescale_literal_context(void);
void __fastcall alz_update_fallback_fenwick(undefined4 param_1,int param_2);
void alz_rescale_token_type(void);
void __fastcall alz_advance_literal_context(undefined4 param_1);
void alz_decode_stream(void);
longlong __fastcall alz_decode_match_or_literal_tag(undefined4 param_1,uint param_2);
void alz_decode_match_distance_length(void);
void alz_decode_literal_class(void);
byte __fastcall alz_decode_literal_adaptive(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall alz_decode_literal_kernel(undefined4 param_1,undefined4 param_2);
void __fastcall alz_accumulate_literal_cost(undefined4 param_1,byte param_2);
void __fastcall alz_encode_literal_kernel(undefined4 param_1,byte param_2);
void __fastcall alz_encode_literal_adaptive(undefined4 param_1,undefined4 param_2);
void alz_encode_literal_and_advance(void);
void alz_encode_match_distance_length(void);
undefined8 __fastcall alz_choose_match_by_cost(undefined4 param_1,undefined4 param_2);
longlong __fastcall alz_encode_match_or_literal_tag(byte *param_1,uint param_2);
void __fastcall alz_encode_token_type(undefined4 param_1,byte param_2);
void alz_encode_stream(void);
undefined8 __fastcall alz_accept_lazy_match(undefined4 param_1,undefined4 param_2);
void alz_find_next_match(void);
void alz_refine_match_by_distance(void);
void alz_find_recent_distance_match(void);
void alz_find_and_insert_tree_match(void);
void alz_insert_tree_position(void);
void alz_select_block_literal_class(void);
void alz_rescale_cost_context(void);
uint __fastcall alz_estimate_class_cost(byte param_1,uint param_2);
uint __fastcall alz_find_class_block_boundary(undefined4 param_1,uint param_2);
int __fastcall alz_estimate_predictor_class_cost(char param_1,uint param_2);
void alz_reset_class_predictor(void);
void alz_predict_next_class_context(void);
void __fastcall alz_update_class_predictor(undefined4 param_1,byte param_2);
undefined1 __fastcall ppm_configure_before_init(undefined4 param_1,undefined1 param_2);
undefined8 __fastcall ppm_initialize(undefined4 param_1,int param_2);
void ppm_release(void);
void ppm_rescale_secondary_records(void);
void ppm_rescale_primary_records(void);
void ppm_promote_binary_model(void);
void ppm_seed_probability_tables(void);
void __fastcall ppm_reset_block_model(undefined4 param_1);
void ppm_rescale_fallback_context(void);
void ppm_rescale_literal_context(void);
void __fastcall ppm_update_fallback_fenwick(undefined4 param_1,int param_2);
void __fastcall ppm_update_literal_context(undefined4 param_1,int param_2);
void __fastcall ppm_update_match_tag_model(undefined4 param_1,byte param_2);
longlong __fastcall ppm_select_window_predictor(undefined4 param_1,uint param_2);
void ppm_update_window_predictors(void);
void __fastcall ppm_update_primary_record(undefined4 param_1);
void ppm_update_secondary_record_light(void);
void __fastcall ppm_update_secondary_record_heavy(undefined4 param_1);
void __fastcall ppm_advance_symbol_state(uint param_1,char param_2);
void ppm_decode_stream(void);
longlong __fastcall ppm_decode_predicted_match(undefined4 param_1,uint param_2);
void ppm_emit_detransformed_symbol(void);
undefined8 __fastcall ppm_decode_match_tag_and_class(undefined4 param_1,undefined4 param_2);
void ppm_decode_literal_cascade(void);
undefined4 __fastcall ppm_decode_adaptive_literal(undefined4 param_1,int param_2);
undefined8 __fastcall ppm_decode_context_kernel(undefined4 param_1,undefined4 param_2);
void __fastcall ppm_accumulate_context_cost(undefined4 param_1,byte param_2);
void __fastcall ppm_encode_context_kernel(undefined4 param_1,byte param_2);
void __fastcall ppm_encode_adaptive_literal(undefined4 param_1,int param_2);
void __fastcall ppm_queue_context_cost_update(undefined4 param_1,undefined4 param_2);
void __fastcall ppm_update_context_cost_average(undefined4 param_1,undefined4 param_2);
void ppm_encode_literal_cascade(void);
void __fastcall ppm_transform_and_prefetch_symbol(undefined4 param_1,undefined4 param_2);
ulonglong __fastcall ppm_encode_predicted_match(undefined4 param_1,undefined4 param_2);
void __fastcall ppm_encode_match_tag(undefined4 param_1,byte param_2);
void ppm_encode_stream(void);
void ppm_select_block_class(void);
void ppm_rescale_cost_context(void);
uint __fastcall ppm_estimate_class_cost(byte param_1,uint param_2);
uint __fastcall ppm_find_class_block_boundary(undefined4 param_1,uint param_2);
int __fastcall ppm_estimate_predictor_class_cost(char param_1,uint param_2);
void ppm_reset_class_predictor(void);
void ppm_predict_next_class_context(void);
void __fastcall ppm_update_class_predictor(undefined4 param_1,byte param_2);
void ppm_read_stream_header(void);
void ppm_write_stream_header(void);
undefined4 __fastcall crt_get_file_attributes(undefined4 param_1,DWORD *param_2);
undefined4 __fastcall crt_set_file_attributes(undefined4 param_1,DWORD param_2);
DWORD __fastcall crt_open_existing_file(undefined4 param_1,undefined4 param_2);
undefined4 __fastcall crt_close_file_os_error(undefined4 param_1,undefined4 param_2);
DWORD __fastcall crt_set_file_dos_timestamp(undefined4 param_1,undefined4 param_2);
void __fastcall crt_copy_string_padded(undefined4 param_1,char *param_2);
longlong __fastcall crt_make_directory(undefined4 param_1,uint param_2);
void __fastcall crt_read_time_with_milliseconds(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_elapsed_milliseconds(undefined4 param_1,undefined4 param_2);
void entry(void);
int crt_get_temp_name_buffer(void);
undefined4 crt_get_runtime_state_handle(void);
void crt_noop_thread_hook(void);
undefined4 __fastcall crt_initialize_process_environment(undefined4 param_1,undefined4 param_2);
void crt_release_process_environment(void);
void __fastcall crt_initialize_executable(undefined4 param_1,undefined4 param_2);
void crt_exit_process(void);
undefined4 crt_is_console_keydown_without_modifier(void);
void __fastcall crt_open_console_handles(undefined4 param_1,undefined4 param_2);
undefined4 __fastcall crt_get_console_input_handle(undefined4 param_1,undefined4 param_2);
undefined4 __fastcall crt_get_console_output_handle(undefined4 param_1,undefined4 param_2);
void crt_noop_math_error_hook(void);
void __fastcall crt_set_errno(undefined4 param_1,undefined4 param_2);
void __fastcall crt_set_errno_to_fourteen(undefined4 param_1,undefined4 param_2);
void __fastcall crt_set_os_error(undefined4 param_1,undefined4 param_2);
void __fastcall crt_report_abnormal_termination(undefined4 param_1);
uint __fastcall crt_mask_fpu_control_word(undefined4 param_1,uint param_2);
undefined8 __fastcall crt_has_active_window(undefined4 param_1,undefined4 param_2);
void __fastcall crt_append_exception_text(undefined4 param_1,char *param_2);
undefined4 __fastcall crt_report_unhandled_exception(undefined4 param_1,undefined4 param_2,undefined4 *param_3);
void __fastcall crt_install_exception_handler(undefined4 param_1);
void __fastcall crt_remove_exception_handler(undefined4 param_1,undefined4 param_2);
void __fastcall crt_console_put_character(undefined4 param_1,undefined4 param_2);
undefined4 __fastcall crt_format_to_callback(undefined *param_1,byte *param_2);
byte * __fastcall crt_parse_format_specifier(undefined4 param_1,int *param_2);
void __fastcall crt_parse_format_flags(undefined4 param_1,int param_2);
void crt_bounded_string_length(void);
void crt_wide_string_multibyte_length(void);
void __fastcall crt_format_zero_padded_integer(undefined4 param_1,char *param_2);
void __fastcall crt_format_fixed16_decimal(undefined4 param_1,uint param_2);
void __fastcall crt_dispatch_float_format(undefined4 param_1);
void crt_apply_format_zero_padding(void);
void __fastcall crt_emit_wide_format_string(undefined *param_1);
ulonglong __fastcall crt_convert_format_argument(undefined4 param_1,int *param_2);
void crt_uppercase_ascii_string_in_place(void);
void __fastcall crt_format_to_string(undefined4 param_1,byte *param_2);
undefined4 crt_format_to_stream(void);
void crt_call_optional_hook(void);
void crt_run_initializers(void);
void __fastcall crt_run_finalizers(undefined4 param_1,byte param_2);
uint * crt_heap_allocate_block(void);
void crt_heap_free_block(void);
undefined8 __fastcall crt_allocate_stream(undefined4 param_1,undefined4 param_2);
void __fastcall crt_recycle_stream(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_flush_stream(undefined4 param_1,undefined4 param_2);
DWORD __fastcall crt_seek_descriptor(undefined4 param_1,uint param_2);
undefined8 __fastcall crt_close_descriptor(undefined4 param_1,undefined4 param_2);
void __fastcall crt_choose_temp_directory(uint param_1,char *param_2);
int crt_hex_digit(void);
void crt_generate_temp_name(void);
undefined8 __fastcall crt_delete_generated_temp_file(undefined4 param_1,undefined4 param_2);
longlong __fastcall crt_delete_file(undefined4 param_1,uint param_2);
undefined8 __fastcall crt_flush_all_streams(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_flush_streams_by_mask(undefined4 param_1,undefined4 param_2);
undefined8 crt_math_zero_result(void);
longlong crt_math_infinity_result(void);
longlong crt_math_infinity_result_alternate(void);
longlong __fastcall crt_math_error_infinity_result(undefined4 param_1,undefined4 param_2);
int __fastcall crt_count_multibyte_characters(undefined4 param_1,uint param_2);
undefined4 __fastcall crt_copy_multibyte_characters(undefined4 param_1,char *param_2);
int __fastcall crt_measure_multibyte_prefix(undefined4 param_1,int param_2);
undefined8 __fastcall crt_read_multibyte_character(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_next_multibyte_character(undefined4 param_1,undefined4 param_2);
void __fastcall crt_write_multibyte_character(undefined4 param_1,char *param_2);
undefined4 crt_multibyte_character_width(void);
byte * __fastcall crt_previous_multibyte_character(undefined4 param_1,byte *param_2);
void __fastcall codec_set_io_callbacks(undefined4 param_1,undefined4 param_2);
void __fastcall codec_refill_input(undefined4 param_1,undefined4 param_2);
void codec_ensure_input_lookahead(void);
undefined8 __fastcall codec_read_byte(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall codec_read_u16_le(undefined4 param_1,undefined4 param_2);
void __fastcall codec_flush_output(undefined4 param_1,undefined4 param_2);
void codec_write_byte(void);
void __fastcall codec_write_byte_twice(undefined4 param_1,undefined4 param_2);
void __fastcall codec_write_byte_three_times(undefined4 param_1,undefined4 param_2);
void __fastcall codec_write_repeated_byte(undefined4 param_1,undefined1 param_2);
void __fastcall codec_write_buffer(undefined4 param_1,undefined4 *param_2);
void __fastcall codec_write_byte_pair(undefined4 param_1,undefined1 param_2);
void codec_write_u16_le(void);
void __fastcall codec_copy_stored_stream(undefined4 param_1,undefined4 param_2);
void __fastcall rle_decode_stream(undefined4 param_1,undefined4 param_2);
void __fastcall rle_encode_stream(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall lz78_initialize(undefined4 param_1,int param_2);
void __fastcall lz78_release(undefined4 param_1,int param_2);
void lz78_reset_decoder(void);
undefined8 __fastcall lz78_read_bits(uint param_1,undefined4 param_2);
void __fastcall lz78_read_long_run(uint param_1,undefined4 param_2);
undefined8 __fastcall lz78_read_symbol(undefined4 param_1,undefined4 param_2);
void lz78_decode_stream(void);
undefined8 __fastcall lz78_prune_decoder_dictionary(undefined4 param_1,undefined4 param_2);
void lz78_reset_encoder(void);
void __fastcall lz78_write_long_run(undefined4 param_1,int param_2);
void lz78_write_symbol(void);
void lz78_encode_stream(void);
void lz78_prune_encoder_dictionary(void);
undefined8 __fastcall lzp_initialize(undefined4 param_1,int param_2);
void lzp_release(void);
void __fastcall lzp_reset_block_model(undefined4 param_1);
void lzp_rescale_context(void);
void __fastcall lzp_update_literal_model(undefined4 param_1,byte param_2);
void lzp_decode_stream(void);
undefined8 __fastcall lzp_decode_literal_kernel(undefined4 param_1,undefined4 param_2);
void __fastcall lzp_decode_literal(undefined4 param_1,undefined4 param_2);
ulonglong __fastcall lzp_decode_predicted_match(undefined4 param_1,uint param_2);
void lzp_encode_stream(void);
void __fastcall lzp_encode_literal_kernel(undefined4 param_1,byte param_2);
void lzp_encode_literal(void);
ulonglong __fastcall lzp_encode_predicted_match(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_query_memory_status(undefined4 param_1,uint param_2);
void __fastcall crt_fill_repeated_dword_pattern(uint param_1,uint param_2);
undefined4 __fastcall crt_fill_words(undefined4 param_1,undefined4 param_2);
uint __fastcall crt_compare_multibyte_prefix(undefined4 param_1,byte *param_2);
undefined8 __fastcall crt_duplicate_string(undefined4 param_1,undefined4 param_2);
void __fastcall crt_build_character_bitmap(undefined4 param_1,undefined4 param_2);
void crt_lowercase_ascii_character(void);
void __fastcall crt_open_variadic(undefined4 param_1,undefined4 param_2,undefined4 param_3,uint param_4,undefined4 param_5,undefined1 param_6);
int __fastcall crt_open_descriptor(undefined4 param_1,uint param_2);
void __fastcall crt_detect_terminal_stream(undefined4 param_1);
undefined8 __fastcall crt_get_character(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_refill_and_get_character(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_refill_stream(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_initialize_heap_arena(undefined4 param_1,undefined4 param_2);
longlong __fastcall crt_grow_heap(undefined4 param_1,uint param_2);
undefined8 __fastcall crt_prepare_and_grow_heap(undefined4 param_1,undefined4 param_2);
longlong __fastcall crt_round_heap_growth_size(undefined4 param_1,uint param_2);
undefined4 crt_decline_heap_allocation_retry(void);
undefined8 __fastcall crt_map_win32_error(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_fail_with_last_error(undefined4 param_1,undefined4 param_2);
void __fastcall crt_filetime_to_dos_datetime(undefined4 param_1,LPWORD param_2);
void __fastcall crt_dos_datetime_to_filetime(undefined4 param_1,WORD param_2);
void __fastcall crt_convert_find_record(undefined4 param_1,undefined1 *param_2);
undefined4 __fastcall crt_find_next_matching_attributes(undefined4 param_1,uint param_2);
int __fastcall crt_compare_ascii_case_insensitive(undefined4 param_1,byte *param_2);
undefined4 * __fastcall crt_get_current_directory(undefined4 param_1,uint param_2);
void __fastcall crt_allocate_stream_buffer(undefined4 param_1);
DWORD __fastcall crt_read_descriptor(undefined4 param_1,LPVOID param_2);
void __fastcall crt_fill_pattern_aligned(uint param_1,uint param_2);
void __fastcall crt_fill_dwords_unrolled(uint param_1,undefined4 param_2);
longlong __fastcall crt_check_file_access(undefined4 param_1,uint param_2);
DWORD __fastcall crt_write_descriptor(undefined4 param_1,LPCVOID param_2);
uint crt_put_character(void);
undefined8 __fastcall crt_tell_descriptor(undefined4 param_1,undefined4 param_2);
char * crt_error_string(void);
uint __cdecl crt_check_extended_division_operands(int param_1,uint param_2,ushort param_3,undefined4 param_4,uint param_5,uint param_6);
void __fdivp_sti_st(void);
void __fdivrp_sti_st(void);
undefined4 __adj_fdiv_m32(uint param_1);
undefined4 crt_adjusted_fdiv_m64(undefined4 param_1,uint param_2);
undefined4 crt_adjusted_fdivr_m32(uint param_1);
undefined4 crt_adjusted_fdivr_m64(undefined4 param_1,uint param_2);
undefined8 __fastcall crt_modf(undefined4 param_1,undefined4 param_2);
void codec_expand_cumulative_lookup_table(void);
void range_decoder_initialize(void);
void range_encoder_initialize(void);
undefined8 __fastcall crt_grow_os_handle_table(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_allocate_file_descriptor(undefined4 param_1,undefined4 param_2);
void crt_release_file_descriptor(void);
uint __fastcall crt_set_os_handle(undefined4 param_1,HANDLE param_2);
undefined8 __fastcall crt_create_placeholder_standard_handle(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_initialize_standard_handles(undefined4 param_1,undefined4 param_2);
void __fastcall crt_map_open_access_flags(undefined4 param_1,undefined4 *param_2);
void __fastcall crt_map_open_sharing_flags(undefined4 param_1,byte *param_2);
void crt_grow_descriptor_flags_table(void);
longlong __fastcall crt_get_descriptor_flags(undefined4 param_1,uint param_2);
uint __fastcall crt_set_descriptor_flags(undefined4 param_1,uint param_2);
undefined4 __fastcall crt_close(undefined4 param_1,undefined4 param_2);
int crt_doserrno_pointer(void);
undefined8 __fastcall crt_get_local_tm_and_milliseconds(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_mktime(undefined4 param_1,undefined4 param_2);
void crt_initialize_main_thread_and_start(void);
undefined8 __fastcall crt_allocate_critical_section(undefined4 param_1,undefined4 param_2);
void crt_lock_recursive(void);
void crt_unlock_recursive(void);
undefined8 __fastcall crt_allocate_thread_data(undefined4 param_1,undefined4 param_2);
undefined8 __fastcall crt_allocate_tls_index(undefined4 param_1,undefined4 param_2);
longlong __fastcall crt_attach_thread_data(undefined4 param_1,uint param_2);
void crt_detach_thread_data(void);
void crt_enable_thread_safe_runtime(void);
DWORD __fastcall crt_get_module_filename_wide_compat(undefined4 param_1,LPWSTR param_2);
undefined8 __fastcall crt_wcsdup(undefined4 param_1,undefined4 param_2);
void __fastcall crt_get_thread_stack_bounds(undefined4 param_1,int *param_2);
void crt_write_fatal_message_and_exit(void);
void __fastcall crt_fatal_error(undefined4 param_1,undefined4 param_2);
void crt_clear_x87_exceptions(void);
void __fastcall crt_wctomb(undefined4 param_1,undefined4 param_2);
char * __fastcall crt_utoa(undefined4 param_1,char *param_2);
undefined4 __fastcall crt_itoa(undefined4 param_1,char *param_2);
void __fastcall crt_report_fatal_runtime_failure(undefined4 param_1);
char * __fastcall crt_uint64_to_string(undefined4 param_1,char *param_2);
char * __fastcall crt_ultoa(undefined4 param_1,char *param_2);
undefined8 __fastcall crt_commit(undefined4 param_1,undefined4 param_2);
void crt_getpid(void);
void crt_invoke_math_error_hook(void);
longlong __fastcall crt_multibyte_terminator_width(undefined4 param_1,uint param_2);
void __fastcall crt_mbsnbcpy(undefined4 param_1,char *param_2);
void __fastcall crt_memmove(undefined4 param_1,undefined4 *param_2);
longlong __fastcall crt_heapmin(undefined4 param_1,uint param_2);
undefined8 __fastcall crt_release_heap_region_memory(undefined4 param_1,undefined4 param_2);
void __fastcall crt_unlink_heap_region(undefined4 param_1);
undefined8 __fastcall crt_heap_free_bytes(undefined4 param_1,undefined4 param_2);
void __fastcall crt_compare_multibyte_char_case_insensitive(undefined4 param_1,undefined4 param_2);
longlong __fastcall crt_isatty(undefined4 param_1,uint param_2);
undefined8 __fastcall crt_getche(undefined4 param_1,undefined4 param_2);
void __fastcall crt_split_double_fraction_bits(undefined4 param_1,uint *param_2);
void __fastcall crt_normalize_double_fraction(undefined4 param_1,uint param_2);
int * __fastcall crt_realloc(undefined4 param_1,int param_2);
longlong __fastcall crt_is_leap_year(undefined4 param_1,uint param_2);
int __fastcall crt_dst_rule_day_of_year(undefined4 param_1,uint param_2);
undefined4 __fastcall crt_compare_dst_transition_order(undefined4 param_1,int param_2);
undefined8 __fastcall crt_determine_daylight_saving(undefined4 param_1,undefined4 param_2);
undefined4 __fastcall crt_time_of_day_before(undefined4 param_1,int *param_2);
undefined8 __fastcall crt_days_before_tm_year(undefined4 param_1,undefined4 param_2);
uint * __fastcall crt_break_down_time(uint *param_1,uint param_2);
void __fastcall crt_tzset(undefined4 param_1,undefined4 param_2);
void __fastcall crt_parse_timezone_decimal(undefined4 param_1,int *param_2);
byte * __fastcall crt_parse_timezone_name_offset(undefined4 param_1,byte *param_2);
char * __fastcall crt_parse_dst_transition_rule(undefined4 param_1,int param_2);
void __fastcall crt_invoke_main_and_exit(undefined4 param_1);
void crt_printf_compute_zero_padding(void);
char * __fastcall crt_prepend_repeated_character(undefined4 param_1,int param_2);
void __fastcall crt_printf_assemble_float_padding(undefined4 param_1,char *param_2);
ulonglong __fastcall crt_printf_format_float(undefined4 param_1,int *param_2);
void __fastcall crt_calloc(undefined4 param_1,undefined4 param_2);
undefined4 __fastcall crt_register_thread_data(undefined4 param_1,int param_2);
void __fastcall crt_unregister_thread_data(undefined4 param_1,undefined4 param_2);
void __fastcall crt_initialize_thread_data_fields(undefined4 param_1);
undefined8 __fastcall crt_wcslen(undefined4 param_1,undefined4 param_2);
undefined4 * __fastcall crt_memcpy(undefined4 param_1,undefined4 *param_2);
undefined4 __fastcall crt_debugger_break_on_error(undefined4 param_1,undefined2 param_2);
undefined8 __fastcall crt_uint64_divide(uint param_1,uint param_2);
void __fastcall crt_copy_multibyte_character(undefined4 param_1,byte *param_2);
void crt_uppercase_multibyte_string(void);
int __fastcall crt_compare_multibyte_character(undefined4 param_1,byte *param_2);
int crt_msize(void);
int * crt_expand(void);
undefined4 __fastcall crt_resize_heap_block_in_place(uint *param_1,int *param_2);
int __fastcall crt_wcstombs(undefined4 param_1,ushort *param_2);
undefined8 __fastcall crt_stack_available(undefined4 param_1,undefined4 param_2);
undefined4 crt_probe_stack_pages(int param_1);
void crt_noop_before_main_hook(void);
void __fastcall crt_double_to_extended(undefined4 param_1,uint *param_2);
void __fastcall crt_extended_multiply_power_of_ten(undefined4 param_1,uint param_2);
void __fastcall crt_extended_scale_decimal(undefined4 param_1,uint param_2);
void __fastcall crt_extended_scale_decimal_wide(undefined4 param_1,uint param_2);
void __fastcall crt_extended_to_decimal_text(undefined4 param_1,int *param_2);
void crt_emit_decimal_eight_digits(void);
void crt_emit_decimal_four_digits(void);
void crt_emit_decimal_two_digits(void);
void __cdecl crt_continue_decimal_digit_conversion(int param_1);
void __fastcall crt_assemble_fixed_decimal(int param_1,char *param_2,char *param_3);
void __fastcall crt_assemble_scientific_decimal(int param_1,undefined4 *param_2,undefined4 *param_3);
undefined4 __fastcall crt_parse_decimal_to_extended(uint param_1,undefined4 *param_2);
undefined8 __fastcall crt_strtod(uint param_1);
undefined4 crt_default_thread_hook_result(void);
void crt_invoke_thread_end_hook(void);
void crt_invoke_thread_registration_hook(void);
void __fastcall crt_extended_multiply(undefined4 param_1,int param_2);
ulonglong __fastcall crt_extended_multiply_core(uint param_1,uint param_2);
void __fastcall crt_extended_divide(undefined4 param_1,int param_2);
longlong __fastcall crt_extended_divide_core(uint param_1,uint param_2);
longlong __fastcall crt_classify_extended(undefined4 param_1,uint param_2);
int crt_extended_to_int32(void);
void __fastcall crt_int32_to_extended(undefined4 param_1,undefined4 *param_2);
void __fastcall crt_extended_subtract(undefined4 param_1,int param_2);
undefined8 __fastcall crt_extended_subtract_core(uint param_1,uint param_2);
void __fastcall crt_decimal_digits_to_extended(undefined4 param_1,undefined8 *param_2);
void __fastcall crt_normalize_wide_integer_mantissa(undefined4 param_1,uint param_2);
void crt_double_negate(void);
void __fastcall crt_extended_to_double(undefined4 param_1,uint *param_2);
void __cdecl crt_thread_entry(undefined4 *param_1);
void __fastcall crt_endthread(undefined4 param_1,undefined4 param_2);

