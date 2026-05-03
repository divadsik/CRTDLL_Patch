#pragma lib <msvcrt.lib>
#include <windows.h>
#include <string.h>

typedef struct { LPCSTR find,repl;}
   PATTERN;

BOOL PatchPattern(LPCSTR file, LPCSTR find, LPCSTR repl, int *outCount)
{
    HANDLE h = CreateFileA(file,GENERIC_READ | GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if (h == INVALID_HANDLE_VALUE)
        return FALSE;

    DWORD size = GetFileSize(h, NULL);
    if (size == INVALID_FILE_SIZE || size == 0) {
        CloseHandle(h);
        return FALSE;
    }

    BYTE *buf = (BYTE*)HeapAlloc(GetProcessHeap(),0,size);
    if (!buf) {
        CloseHandle(h);
        return FALSE;
    }

    DWORD read;
    SetFilePointer(h,0,NULL,FILE_BEGIN);
    if (!ReadFile(h, buf, size, &read, NULL) || read != size) {
        HeapFree(GetProcessHeap(), 0, buf);
        CloseHandle(h);
        return FALSE;
    }

    DWORD flen = lstrlenA(find),rlen = lstrlenA(repl);
 
    int count = 0;

    if (flen == rlen && flen > 0) {
        for (DWORD i = 0; i + flen <= size; i++) {
            if (memcmp(buf + i, find, flen) == 0) {
                memcpy(buf + i, repl, rlen);
                count++;
            }
        }
    }

    SetFilePointer(h,0,NULL,FILE_BEGIN);
    DWORD written;
    WriteFile(h,buf,size,&written,NULL);

    HeapFree(GetProcessHeap(),0,buf);
    CloseHandle(h);

    if (outCount) *outCount = count;
    return TRUE;
}

void MakeBackup(LPCSTR path)
{
    char bak[MAX_PATH];
    lstrcpynA(bak, path, MAX_PATH);
    lstrcatA(bak, ".bak");
    CopyFileA(path, bak, FALSE);
}

int WINAPI WinMain(HINSTANCE hInst,HINSTANCE hPrev,LPSTR lpCmdLine,int nShow)
{
    
    if (!lpCmdLine || !*lpCmdLine) {
        MessageBoxA(NULL,"      Usage;  patch.exe [ filename.exe ]   \n"
        "              Drop File over the Icon","  CRTDLL?MSVCRT Patcher",MB_OK | MB_ICONINFORMATION);
        return 0;
    }

   
    char file[MAX_PATH];
    lstrcpynA(file,lpCmdLine,MAX_PATH);
    if (file[0] == '\"') {
        char *p = file + 1;
        char *q = file;
        while (*p && *p != '\"') *q++ = *p++;
        *q = 0;
    }

    MakeBackup(file);

    PATTERN patterns[] = {
    { "CRTDLL.DLL","MSVCRT.DLL"   },
    { "__GetMainArgs","__getmainargs"}
    };

    int total = 0;
    for (int i = 0; i < (int)(sizeof(patterns)/sizeof(patterns[0])); i++) {
        int c = 0;
        PatchPattern(file, patterns[i].find, patterns[i].repl, &c);
        total += c;
    }

    char msg[256];
    wsprintfA(msg,"  any: %s\nBackup: %s.bak\n\nReplaced deposits: %d\n\n"
                  "CRTDLL.DLL ? MSVCRT.DLL\n__GetMainArgs ? __getmainargs",file,file,total);

    MessageBoxA(NULL,msg,"  CRTDLL?MSVCRT Patcher",MB_OK | MB_ICONINFORMATION);
    return 0;
}
