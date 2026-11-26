#pragma once

#include "../core/AppSettings.hpp"
#include <string>

namespace hzip::i18n {

struct Strings {
    const wchar_t* appTitle;
    const wchar_t* brandSubtitle;

    // Toolbar
    const wchar_t* btnOpen;
    const wchar_t* btnAdd;
    const wchar_t* btnExtract;
    const wchar_t* btnTest;
    const wchar_t* btnDelete;
    const wchar_t* btnInfo;
    const wchar_t* btnSettings;
    const wchar_t* btnLanguage;

    // Navigation & Browser
    const wchar_t* lblPath;
    const wchar_t* btnUp;
    const wchar_t* lblSearch;
    const wchar_t* colName;
    const wchar_t* colSize;
    const wchar_t* colPacked;
    const wchar_t* colRatio;
    const wchar_t* colMethod;
    const wchar_t* colModified;
    const wchar_t* emptyDropHint;
    const wchar_t* statusReady;
    const wchar_t* statusItemsSummary;

    // Compress / Add Dialog
    const wchar_t* dlgAddTitle;
    const wchar_t* lblOutputArchive;
    const wchar_t* btnBrowse;
    const wchar_t* lblFormat;
    const wchar_t* lblSpeedPreset;
    const wchar_t* presetStore;
    const wchar_t* presetUltraFastZstd;
    const wchar_t* presetFast;
    const wchar_t* presetNormal;
    const wchar_t* presetUltraLzma2;
    const wchar_t* lblThreads;
    const wchar_t* threadsAuto;
    const wchar_t* lblPassword;
    const wchar_t* chkEncryptNames;
    const wchar_t* lblSplitVolume;
    const wchar_t* splitNone;
    const wchar_t* splitCustomPlaceholder;
    const wchar_t* chkSolid;
    const wchar_t* btnStartCompress;
    const wchar_t* btnCancel;

    // Extract Dialog
    const wchar_t* dlgExtractTitle;
    const wchar_t* lblExtractDest;
    const wchar_t* chkExtractFolder;
    const wchar_t* lblExtractPassword;
    const wchar_t* btnStartExtract;

    // Progress Dialog
    const wchar_t* dlgProgressCompress;
    const wchar_t* dlgProgressExtract;
    const wchar_t* dlgProgressTest;
    const wchar_t* dlgProgressDelete;
    const wchar_t* lblSpeed;
    const wchar_t* lblRatio;
    const wchar_t* lblSizeBeforeAfter;
    const wchar_t* lblThreadsActive;
    const wchar_t* lblEta;
    const wchar_t* btnPause;
    const wchar_t* btnResume;
    const wchar_t* msgCompleted;
    const wchar_t* msgCancelled;
    const wchar_t* msgTestOk;

    // Info Dialog
    const wchar_t* dlgInfoTitle;
    const wchar_t* infoFormat;
    const wchar_t* infoFilesDirs;
    const wchar_t* infoOriginalSize;
    const wchar_t* infoPackedSize;
    const wchar_t* infoRatio;
    const wchar_t* infoSolid;
    const wchar_t* infoEncrypted;
    const wchar_t* infoMethod;
    const wchar_t* infoVolumes;
    const wchar_t* yesText;
    const wchar_t* noText;

    // Settings Dialog
    const wchar_t* dlgSettingsTitle;
    const wchar_t* lblUiLang;
    const wchar_t* langArabic;
    const wchar_t* langEnglish;
    const wchar_t* lblDefaultThreads;
    const wchar_t* lblDefaultPreset;
    const wchar_t* chkContextMenu;
    const wchar_t* chkFileAssoc;
    const wchar_t* btnApplySave;

    // Password Prompt & Messages
    const wchar_t* dlgPasswordTitle;
    const wchar_t* msgEnterPassword;
    const wchar_t* msgNoArchiveOpen;
    const wchar_t* msgSelectItemsDelete;
    const wchar_t* msgConfirmDelete;
    const wchar_t* msgReadOnlyFormat;
    const wchar_t* msgDllMissing;
    const wchar_t* msgErrorTitle;
    const wchar_t* msgSuccessTitle;

    // Context Menu Labels
    const wchar_t* ctxExtractHere;
    const wchar_t* ctxExtractFolder;
    const wchar_t* ctxAddToArchive;
    const wchar_t* ctxQuick7z;
    const wchar_t* ctxQuickZip;
};

inline const Strings& getStrings(UiLanguage lang) noexcept {
    static constexpr Strings kArabic{
        L"H-ZIP — مدير الأرشيف فائق السرعة",
        L"تطبيقات الحمزه | AlHamza Apps",

        L"فتح",
        L"إضافة",
        L"استخراج",
        L"فحص",
        L"حذف",
        L"معلومات",
        L"إعدادات",
        L"EN",

        L"المسار:",
        L"أعلى",
        L"بحث:",
        L"الاسم",
        L"الحجم الأصلي",
        L"الحجم المضغوط",
        L"النسبة",
        L"الخوارزمية",
        L"تاريخ التعديل",
        L"اسحب وأفلت الملفات أو الأرشيفات هنا للضغط أو التصفح الفوري\nكما يمكنك سحب الملفات من داخل القائمة وإفلاتها خارج البرنامج",
        L"جاهز",
        L"العناصر: %zu | الحجم: %s | المضغوط: %s | التوفير: %.1f%%",

        L"إضافة إلى أرشيف — H-ZIP",
        L"ملف الأرشيف الناتج:",
        L"تصفح...",
        L"صيغة الأرشيف:",
        L"وضع السرعة والضغط:",
        L"تخزين فقط (Store)",
        L"فائق السرعة (Ultra-Fast Zstd)",
        L"سريع (Fast)",
        L"عادي (Normal)",
        L"أقصى ضغط (Ultra LZMA2)",
        L"عدد الأنوية (Threads):",
        L"تلقائي (كامل المعالج)",
        L"كلمة المرور (AES-256):",
        L"تشفير أسماء الملفات (7z)",
        L"تقسيم الأرشيف (Volumes):",
        L"ملف واحد (بدون تقسيم)",
        L"حجم مخصص بالميجابايت (مثال: 250)",
        L"ضغط صلب (Solid Archive)",
        L"بدء الضغط",
        L"إلغاء",

        L"استخراج الأرشيف — H-ZIP",
        L"مجلد الاستخراج:",
        L"استخراج داخل مجلد باسم الأرشيف",
        L"كلمة المرور (إن وجدت):",
        L"بدء الاستخراج",

        L"جاري الضغط...",
        L"جاري الاستخراج...",
        L"جاري فحص سلامة الأرشيف...",
        L"جاري تحديث الأرشيف...",
        L"السرعة اللحظية:",
        L"نسبة الضغط:",
        L"الحجم (قبل / بعد):",
        L"الأنوية المستخدمة:",
        L"الوقت المتبقي:",
        L"إيقاف مؤقت",
        L"استئناف",
        L"اكتملت العملية بنجاح!",
        L"تم إلغاء العملية.",
        L"الأرشيف سليم 100% بدون أخطاء.",

        L"معلومات الأرشيف — H-ZIP",
        L"الصيغة:",
        L"الملفات / المجلدات:",
        L"الحجم الأصلي:",
        L"الحجم المضغوط:",
        L"نسبة الضغط:",
        L"ضغط صلب (Solid):",
        L"مشفر (AES):",
        L"الخوارزمية:",
        L"الأجزاء (Volumes):",
        L"نعم",
        L"لا",

        L"الإعدادات — H-ZIP",
        L"لغة الواجهة:",
        L"العربية (RTL)",
        L"English (LTR)",
        L"الأنوية الافتراضية:",
        L"وضع السرعة الافتراضي:",
        L"تفعيل قائمة كليك يمين في Windows (Context Menu)",
        L"ربط صيغ الأرشيف بأيقونة H-ZIP",
        L"حفظ وتطبيق",

        L"أرشيف محمي بكلمة مرور",
        L"أدخل كلمة المرور لفتح الأرشيف:",
        L"يرجى فتح أرشيف أو اختيار ملفات أولاً.",
        L"يرجى تحديد عنصر واحد على الأقل للحذف.",
        L"هل أنت متأكد من حذف العناصر المحددة من الأرشيف؟",
        L"هذه الصيغة للتصفح وفك الضغط فقط ولا تدعم التعديل أو الإنشاء.",
        L"تعذر تحميل نواة الضغط 7z.dll. تأكد من وجودها بجانب H-ZIP.exe.",
        L"خطأ — H-ZIP",
        L"تم — H-ZIP",

        L"H-ZIP -> فك الضغط هنا",
        L"H-ZIP -> فك الضغط في مجلد منفصل",
        L"H-ZIP -> ضغط إلى أرشيف...",
        L"H-ZIP -> ضغط سريع إلى .7z",
        L"H-ZIP -> ضغط سريع إلى .zip"
    };

    static constexpr Strings kEnglish{
        L"H-ZIP — High-Performance Archive Manager",
        L"AlHamza Apps | تطبيقات الحمزه",

        L"Open",
        L"Add",
        L"Extract",
        L"Test",
        L"Delete",
        L"Info",
        L"Settings",
        L"عربي",

        L"Path:",
        L"Up",
        L"Search:",
        L"Name",
        L"Original Size",
        L"Packed Size",
        L"Ratio",
        L"Method",
        L"Modified",
        L"Drag & drop files or archives here to compress or browse instantly\nYou can also drag items out of this list directly to Explorer",
        L"Ready",
        L"Items: %zu | Size: %s | Packed: %s | Saved: %.1f%%",

        L"Add to Archive — H-ZIP",
        L"Output Archive:",
        L"Browse...",
        L"Archive Format:",
        L"Speed / Compression Mode:",
        L"Store Only (No Compression)",
        L"Ultra-Fast Zstd",
        L"Fast",
        L"Normal",
        L"Ultra LZMA2",
        L"CPU Threads:",
        L"Auto (All Cores)",
        L"Password (AES-256):",
        L"Encrypt File Names (7z)",
        L"Split to Volumes:",
        L"Single File (No Split)",
        L"Custom MB (e.g. 250)",
        L"Solid Archive",
        L"Compress",
        L"Cancel",

        L"Extract Archive — H-ZIP",
        L"Destination Folder:",
        L"Extract into archive-named subfolder",
        L"Password (optional):",
        L"Extract",

        L"Compressing...",
        L"Extracting...",
        L"Testing Archive Integrity...",
        L"Updating Archive...",
        L"Live Speed:",
        L"Compression Ratio:",
        L"Size (Before / After):",
        L"Threads Used:",
        L"Time Remaining:",
        L"Pause",
        L"Resume",
        L"Operation completed successfully!",
        L"Operation cancelled.",
        L"Archive integrity verified — 0 errors.",

        L"Archive Information — H-ZIP",
        L"Format:",
        L"Files / Folders:",
        L"Original Size:",
        L"Packed Size:",
        L"Compression Ratio:",
        L"Solid Archive:",
        L"Encrypted (AES):",
        L"Method:",
        L"Volumes:",
        L"Yes",
        L"No",

        L"Settings — H-ZIP",
        L"Interface Language:",
        L"Arabic (RTL)",
        L"English (LTR)",
        L"Default CPU Threads:",
        L"Default Speed Preset:",
        L"Enable Windows Right-Click Context Menu",
        L"Associate Archive Extensions with H-ZIP Icon",
        L"Save & Apply",

        L"Encrypted Archive",
        L"Enter archive password:",
        L"Please open an archive or select files first.",
        L"Please select at least one item to delete.",
        L"Are you sure you want to delete the selected items from the archive?",
        L"This format is read/browse-only and does not support creation or editing.",
        L"Failed to load 7z.dll next to H-ZIP.exe.",
        L"Error — H-ZIP",
        L"Done — H-ZIP",

        L"H-ZIP -> Extract Here",
        L"H-ZIP -> Extract to Separate Folder",
        L"H-ZIP -> Add to Archive...",
        L"H-ZIP -> Quick Compress to .7z",
        L"H-ZIP -> Quick Compress to .zip"
    };

    return lang == UiLanguage::English ? kEnglish : kArabic;
}

} // namespace hzip::i18n
