#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <ole2.h>

#include <filesystem>
#include <functional>
#include <vector>

namespace hzip::shell {

class ArchiveDropTarget final : public IDropTarget {
public:
    using DropFilesFn = std::function<void(const std::vector<std::filesystem::path>&)>;

    explicit ArchiveDropTarget(HWND hwnd, DropFilesFn onDrop);
    ~ArchiveDropTarget();

    // IUnknown
    IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv) override;
    IFACEMETHODIMP_(ULONG) AddRef() override;
    IFACEMETHODIMP_(ULONG) Release() override;

    // IDropTarget
    IFACEMETHODIMP DragEnter(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect) override;
    IFACEMETHODIMP DragOver(DWORD grfKeyState, POINTL pt, DWORD* pdwEffect) override;
    IFACEMETHODIMP DragLeave() override;
    IFACEMETHODIMP Drop(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect) override;

private:
    long m_refCount = 1;
    HWND m_hwnd = nullptr;
    DropFilesFn m_onDrop;
    bool m_canAccept = false;

    static bool extractDropFiles(IDataObject* pDataObj, std::vector<std::filesystem::path>& outFiles);
};

// Initiates an OLE drag-and-drop operation out of H-ZIP into Explorer/Desktop
HRESULT startOutDragDrop(const std::vector<std::filesystem::path>& filePaths);

} // namespace hzip::shell
