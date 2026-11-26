#include "OleDragDrop.hpp"

#include <shellapi.h>
#include <shlobj.h>

#include <algorithm>
#include <cstring>

namespace fs = std::filesystem;

namespace hzip::shell {

namespace {

class FileDataObject final : public IDataObject {
public:
    explicit FileDataObject(std::vector<fs::path> paths) : m_paths(std::move(paths)) {}

    IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        if (riid == IID_IUnknown || riid == IID_IDataObject) {
            *ppv = static_cast<IDataObject*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    IFACEMETHODIMP_(ULONG) AddRef() override {
        return static_cast<ULONG>(InterlockedIncrement(&m_ref));
    }

    IFACEMETHODIMP_(ULONG) Release() override {
        ULONG res = static_cast<ULONG>(InterlockedDecrement(&m_ref));
        if (res == 0) delete this;
        return res;
    }

    IFACEMETHODIMP GetData(FORMATETC* pFmt, STGMEDIUM* pMed) override {
        if (!pFmt || !pMed) return E_INVALIDARG;
        if (pFmt->cfFormat != CF_HDROP || !(pFmt->tymed & TYMED_HGLOBAL)) {
            return DV_E_FORMATETC;
        }

        std::wstring blob;
        for (const auto& p : m_paths) {
            blob += p.wstring();
            blob.push_back(L'\0');
        }
        blob.push_back(L'\0');

        const SIZE_T totalBytes = sizeof(DROPFILES) + blob.size() * sizeof(wchar_t);
        HGLOBAL hMem = GlobalAlloc(GHND | GMEM_SHARE, totalBytes);
        if (!hMem) return E_OUTOFMEMORY;

        auto* df = static_cast<DROPFILES*>(GlobalLock(hMem));
        if (!df) {
            GlobalFree(hMem);
            return E_OUTOFMEMORY;
        }
        df->pFiles = sizeof(DROPFILES);
        df->pt = {0, 0};
        df->fNC = FALSE;
        df->fWide = TRUE;
        std::memcpy(reinterpret_cast<BYTE*>(df) + sizeof(DROPFILES), blob.data(), blob.size() * sizeof(wchar_t));
        GlobalUnlock(hMem);

        pMed->tymed = TYMED_HGLOBAL;
        pMed->hGlobal = hMem;
        pMed->pUnkForRelease = nullptr;
        return S_OK;
    }

    IFACEMETHODIMP GetDataHere(FORMATETC*, STGMEDIUM*) override { return E_NOTIMPL; }

    IFACEMETHODIMP QueryGetData(FORMATETC* pFmt) override {
        if (!pFmt) return E_INVALIDARG;
        return (pFmt->cfFormat == CF_HDROP && (pFmt->tymed & TYMED_HGLOBAL)) ? S_OK : DV_E_FORMATETC;
    }

    IFACEMETHODIMP GetCanonicalFormatEtc(FORMATETC*, FORMATETC* pOut) override {
        if (pOut) pOut->ptd = nullptr;
        return DATA_S_SAMEFORMATETC;
    }

    IFACEMETHODIMP SetData(FORMATETC*, STGMEDIUM*, BOOL) override { return E_NOTIMPL; }

    IFACEMETHODIMP EnumFormatEtc(DWORD dwDir, IEnumFORMATETC** ppEnum) override {
        if (dwDir != DATADIR_GET) return E_NOTIMPL;
        FORMATETC fmt{CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
        return SHCreateStdEnumFmtEtc(1, &fmt, ppEnum);
    }

    IFACEMETHODIMP DAdvise(FORMATETC*, DWORD, IAdviseSink*, DWORD*) override { return OLE_E_ADVISENOTSUPPORTED; }
    IFACEMETHODIMP DUnadvise(DWORD) override { return OLE_E_ADVISENOTSUPPORTED; }
    IFACEMETHODIMP EnumDAdvise(IEnumSTATDATA**) override { return OLE_E_ADVISENOTSUPPORTED; }

private:
    long m_ref = 1;
    std::vector<fs::path> m_paths;
};

class SimpleDropSource final : public IDropSource {
public:
    IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        if (riid == IID_IUnknown || riid == IID_IDropSource) {
            *ppv = static_cast<IDropSource*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    IFACEMETHODIMP_(ULONG) AddRef() override {
        return static_cast<ULONG>(InterlockedIncrement(&m_ref));
    }

    IFACEMETHODIMP_(ULONG) Release() override {
        ULONG res = static_cast<ULONG>(InterlockedDecrement(&m_ref));
        if (res == 0) delete this;
        return res;
    }

    IFACEMETHODIMP QueryContinueDrag(BOOL fEscapePressed, DWORD grfKeyState) override {
        if (fEscapePressed) return DRAGDROP_S_CANCEL;
        if (!(grfKeyState & MK_LBUTTON)) return DRAGDROP_S_DROP;
        return S_OK;
    }

    IFACEMETHODIMP GiveFeedback(DWORD) override {
        return DRAGDROP_S_USEDEFAULTCURSORS;
    }

private:
    long m_ref = 1;
};

} // namespace

ArchiveDropTarget::ArchiveDropTarget(HWND hwnd, DropFilesFn onDrop)
    : m_hwnd(hwnd), m_onDrop(std::move(onDrop)) {}

ArchiveDropTarget::~ArchiveDropTarget() = default;

IFACEMETHODIMP ArchiveDropTarget::QueryInterface(REFIID riid, void** ppv) {
    if (!ppv) return E_POINTER;
    if (riid == IID_IUnknown || riid == IID_IDropTarget) {
        *ppv = static_cast<IDropTarget*>(this);
        AddRef();
        return S_OK;
    }
    *ppv = nullptr;
    return E_NOINTERFACE;
}

IFACEMETHODIMP_(ULONG) ArchiveDropTarget::AddRef() {
    return static_cast<ULONG>(InterlockedIncrement(&m_refCount));
}

IFACEMETHODIMP_(ULONG) ArchiveDropTarget::Release() {
    ULONG res = static_cast<ULONG>(InterlockedDecrement(&m_refCount));
    if (res == 0) delete this;
    return res;
}

bool ArchiveDropTarget::extractDropFiles(IDataObject* pDataObj, std::vector<fs::path>& outFiles) {
    outFiles.clear();
    if (!pDataObj) return false;

    FORMATETC fmt{CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
    STGMEDIUM med{};
    if (FAILED(pDataObj->GetData(&fmt, &med))) {
        return false;
    }
    HDROP hDrop = static_cast<HDROP>(GlobalLock(med.hGlobal));
    if (hDrop) {
        const UINT count = DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0);
        outFiles.reserve(count);
        for (UINT i = 0; i < count; ++i) {
            const UINT len = DragQueryFileW(hDrop, i, nullptr, 0);
            if (len > 0) {
                std::wstring p(len + 1, L'\0');
                DragQueryFileW(hDrop, i, p.data(), len + 1);
                p.resize(len);
                outFiles.emplace_back(std::move(p));
            }
        }
        GlobalUnlock(med.hGlobal);
    }
    ReleaseStgMedium(&med);
    return !outFiles.empty();
}

IFACEMETHODIMP ArchiveDropTarget::DragEnter(IDataObject* pDataObj, DWORD, POINTL, DWORD* pdwEffect) {
    FORMATETC fmt{CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
    m_canAccept = (pDataObj && SUCCEEDED(pDataObj->QueryGetData(&fmt)));
    if (pdwEffect) {
        *pdwEffect = m_canAccept ? DROPEFFECT_COPY : DROPEFFECT_NONE;
    }
    return S_OK;
}

IFACEMETHODIMP ArchiveDropTarget::DragOver(DWORD, POINTL, DWORD* pdwEffect) {
    if (pdwEffect) {
        *pdwEffect = m_canAccept ? DROPEFFECT_COPY : DROPEFFECT_NONE;
    }
    return S_OK;
}

IFACEMETHODIMP ArchiveDropTarget::DragLeave() {
    m_canAccept = false;
    return S_OK;
}

IFACEMETHODIMP ArchiveDropTarget::Drop(IDataObject* pDataObj, DWORD, POINTL, DWORD* pdwEffect) {
    std::vector<fs::path> files;
    if (extractDropFiles(pDataObj, files)) {
        if (pdwEffect) *pdwEffect = DROPEFFECT_COPY;
        if (m_onDrop) m_onDrop(files);
    } else if (pdwEffect) {
        *pdwEffect = DROPEFFECT_NONE;
    }
    m_canAccept = false;
    return S_OK;
}

HRESULT startOutDragDrop(const std::vector<fs::path>& filePaths) {
    if (filePaths.empty()) return E_INVALIDARG;
    auto* dataObj = new FileDataObject(filePaths);
    auto* dropSrc = new SimpleDropSource();
    DWORD effect = DROPEFFECT_NONE;
    const HRESULT hr = DoDragDrop(dataObj, dropSrc, DROPEFFECT_COPY, &effect);
    dataObj->Release();
    dropSrc->Release();
    return hr;
}

} // namespace hzip::shell
