// mklnk.cpp - 创建 Windows 桌面快捷方式（.lnk）
// 用法: mklnk.exe <目标 exe> <lnk 路径> [工作目录] [描述] [图标路径]
// 编译: g++ -std=c++14 -O2 -municode -DUNICODE -D_UNICODE tools/mklnk.cpp -o tools/mklnk.exe -lole32 -luuid -lshell32
#include <windows.h>
#include <shlobj.h>
#include <objbase.h>
#include <stdio.h>

int wmain(int argc, wchar_t** argv) {
    if (argc < 3) {
        wprintf(L"usage: mklnk <target.exe> <shortcut.lnk> [workdir] [description] [icon]\n");
        return 1;
    }
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) { wprintf(L"CoInitializeEx failed: 0x%08lX\n", (unsigned long)hr); return 2; }

    IShellLinkW* sl = NULL;
    hr = CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&sl);
    if (FAILED(hr) || !sl) { wprintf(L"CoCreateInstance failed: 0x%08lX\n", (unsigned long)hr); CoUninitialize(); return 3; }

    sl->SetPath(argv[1]);
    if (argc > 3 && argv[3][0]) sl->SetWorkingDirectory(argv[3]);
    if (argc > 4 && argv[4][0]) sl->SetDescription(argv[4]);
    if (argc > 5 && argv[5][0]) sl->SetIconLocation(argv[5], 0);

    IPersistFile* pf = NULL;
    hr = sl->QueryInterface(IID_IPersistFile, (void**)&pf);
    if (FAILED(hr) || !pf) { wprintf(L"QueryInterface failed: 0x%08lX\n", (unsigned long)hr); sl->Release(); CoUninitialize(); return 4; }
    hr = pf->Save(argv[2], TRUE);
    pf->Release();
    sl->Release();
    CoUninitialize();
    if (FAILED(hr)) { wprintf(L"Save failed: 0x%08lX\n", (unsigned long)hr); return 5; }
    wprintf(L"ok: %ls\n", argv[2]);
    return 0;
}
