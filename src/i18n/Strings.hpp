#pragma once

#include "../core/AppSettings.hpp"
#include <string>

namespace hzip::i18n {

struct Strings {
    const wchar_t* appTitle;
    const wchar_t* brandSubtitle;

    // Top Menu Bar (WinRAR-style)
    const wchar_t* menuFile;
    const wchar_t* menuFileOpen;
    const wchar_t* menuFileBrowseFolder;
    const wchar_t* menuFileCloseArchive;
    const wchar_t* menuFileExit;

    const wchar_t* menuCommands;
    const wchar_t* menuTools;
    const wchar_t* menuToolsQuick7z;
    const wchar_t* menuToolsQuickZip;

    const wchar_t* menuFavorites;
    const wchar_t* favDesktop;
    const wchar_t* favDocuments;
    const wchar_t* favDownloads;
    const wchar_t* favHome;

    const wchar_t* menuOptions;
    const wchar_t* menuOptionsToggleCtx;
    const wchar_t* menuHelp;
    const wchar_t* menuHelpAbout;
    const wchar_t* aboutText;

    // Toolbar (WinRAR-style: Icon + Arabic/English label underneath)
    const wchar_t* btnAdd;
    const wchar_t* btnExtractTo;
    const wchar_t* btnTest;
    const wchar_t* btnView;
    const wchar_t* btnDelete;
    const wchar_t* btnInfo;
    const wchar_t* btnSettings;

    // Navigation & Browser
    const wchar_t* lblPath;
    const wchar_t* btnUp;
    const wchar_t* lblSearch;
    const wchar_t* colName;
    const wchar_t* colSize;
    const wchar_t* colPacked;
    const wchar_t* colType;
    const wchar_t* colModified;
    const wchar_t* colRatio;
    const wchar_t* typeFolder;
    const wchar_t* typeArchive;
    const wchar_t* typeFile;
    const wchar_t* emptyDropHint;
    const wchar_t* statusReady;
    const wchar_t* statusItemsSummary;
    const wchar_t* statusFolderSummary;

    // Compress / Add Dialog (WinRAR-style)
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
    const wchar_t* msgSelectItemsAdd;
    const wchar_t* msgSelectItemsDelete;
    const wchar_t* msgConfirmDelete;
    const wchar_t* msgReadOnlyFormat;
    const wchar_t* msgDllMissing;
    const wchar_t* msgErrorTitle;
    const wchar_t* msgSuccessTitle;

    // Context Menu Labels (Arabic Unicode UTF-16)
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

        L"ملف",
        L"فتح أرشيف...",
        L"استعراض مجلد...",
        L"إغلاق الأرشيف",
        L"خروج",

        L"أوامر",
        L"أدوات",
        L"ضغط سريع إلى .7z",
        L"ضغط سريع إلى .zip",

        L"المفضلة",
        L"سطح المكتب",
        L"المستندات",
        L"التنزيلات",
        L"المجلد الرئيسي",

        L"خيارات",
        L"تفعيل/تعطيل قائمة كليك يمين",
        L"مساعدة",
        L"حول H-ZIP",
        L"H-ZIP v1.0.0\nتطبيقات الحمزه (AlHamza Apps)\n\nمدير أرشيف احترافي فائق السرعة بالوضع الليلي مبني بـ C++20 و bit7z / 7-Zip-zstd.",

        L"إضافة",
        L"استخراج إلى",
        L"فحص",
        L"عرض",
        L"حذف",
        L"معلومات",
        L"إعدادات",

        L"المسار:",
        L"أعلى",
        L"بحث:",
        L"الاسم",
        L"الحجم",
        L"الحجم المضغوط",
        L"النوع",
        L"تاريخ التعديل",
        L"نسبة الضغط",
        L"مجلد ملفات",
        L"أرشيف",
        L"ملف",
        L"اسحب وأفلت الملفات أو الأرشيفات هنا للضغط أو التصفح الفوري",
        L"جاهز",
        L"الأرشيف: %zu عنصر | الحجم: %s | المضغوط: %s | التوفير: %.1f%%",
        L"المجلد المحلي: %zu عنصر | إجمالي حجم الملفات: %s | انقر مرتين لفتح الأرشيف",

        L"إضافة إلى الأرشيف — H-ZIP",
        L"اسم الأرشيف ومكان الحفظ:",
        L"تصفح...",
        L"صيغة الأرشيف (Archive Format):",
        L"مستوى الضغط والسرعة:",
        L"تخزين فقط (Store)",
        L"فائق السرعة (Ultra-Fast Zstd)",
        L"سريع (Fast)",
        L"عادي (Normal)",
        L"أقصى ضغط (Ultra LZMA2)",
        L"عدد الأنوية (Threads):",
        L"تلقائي (كامل المعالج)",
        L"كلمة المرور (AES-256):",
        L"تشفير أسماء الملفات (7z)",
        L"تقسيم إلى أجزاء (Split Volumes):",
        L"ملف واحد (بدون تقسيم)",
        L"حجم مخصص بالميجابايت (مثال: 250)",
        L"أرشيف صلب (Solid Archive)",
        L"موافق — بدء الضغط",
        L"إلغاء",

        L"استخراج إلى — H-ZIP",
        L"مجلد الوجهة للاستخراج:",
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
        L"تفعيل قائمة كليك يمين العربية في Windows",
        L"ربط صيغ الأرشيف بأيقونة H-ZIP",
        L"حفظ وتطبيق",

        L"أرشيف محمي بكلمة مرور",
        L"أدخل كلمة المرور لفتح الأرشيف:",
        L"يرجى فتح أرشيف أولاً أو تحديد ملف أرشيف من القائمة.",
        L"يرجى تحديد ملف أو مجلد واحد على الأقل لضغطه.",
        L"يرجى تحديد عنصر واحد على الأقل للحذف.",
        L"هل أنت متأكد من حذف العناصر المحددة؟",
        L"هذه الصيغة للتصفح وفك الضغط فقط ولا تدعم الإنشاء أو الحذف.",
        L"تعذر تحميل نواة الضغط 7z.dll. تأكد من وجودها بجانب H-ZIP.exe.",
        L"خطأ — H-ZIP",
        L"تم — H-ZIP",

        L"فك الضغط هنا (H-ZIP)",
        L"فك الضغط إلى مجلد منفصل (H-ZIP)",
        L"إضافة إلى الأرشيف... (H-ZIP)",
        L"ضغط سريع إلى .7z (H-ZIP)",
        L"ضغط سريع إلى .zip (H-ZIP)"
    };

    static constexpr Strings kEnglish{
        L"H-ZIP — High-Performance Archive Manager",
        L"AlHamza Apps | تطبيقات الحمزه",

        L"File",
        L"Open Archive...",
        L"Browse Folder...",
        L"Close Archive",
        L"Exit",

        L"Commands",
        L"Tools",
        L"Quick Compress to .7z",
        L"Quick Compress to .zip",

        L"Favorites",
        L"Desktop",
        L"Documents",
        L"Downloads",
        L"Home Folder",

        L"Options",
        L"Toggle Windows Context Menu",
        L"Help",
        L"About H-ZIP",
        L"H-ZIP v1.0.0\nAlHamza Apps (تطبيقات الحمزه)\n\nHigh-performance Dark Mode archive manager powered by C++20 and bit7z / 7-Zip-zstd.",

        L"Add",
        L"Extract To",
        L"Test",
        L"View",
        L"Delete",
        L"Info",
        L"Settings",

        L"Path:",
        L"Up",
        L"Search:",
        L"Name",
        L"Size",
        L"Packed Size",
        L"Type",
        L"Modified",
        L"Ratio",
        L"File Folder",
        L"Archive",
        L"File",
        L"Drag & drop files or archives here to compress or browse instantly",
        L"Ready",
        L"Archive: %zu items | Size: %s | Packed: %s | Saved: %.1f%%",
        L"Local Folder: %zu items | Total Size: %s | Double-click an archive to open",

        L"Add to Archive — H-ZIP",
        L"Output Archive Name:",
        L"Browse...",
        L"Archive Format:",
        L"Compression / Speed Level:",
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
        L"OK — Compress",
        L"Cancel",

        L"Extract To — H-ZIP",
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
        L"Enable Arabic Windows Right-Click Context Menu",
        L"Associate Archive Extensions with H-ZIP Icon",
        L"Save & Apply",

        L"Encrypted Archive",
        L"Enter archive password:",
        L"Please open or select an archive first.",
        L"Please select at least one file or folder to add.",
        L"Please select at least one item to delete.",
        L"Are you sure you want to delete the selected items?",
        L"This format is read/browse-only and does not support creation or deletion.",
        L"Failed to load 7z.dll next to H-ZIP.exe.",
        L"Error — H-ZIP",
        L"Done — H-ZIP",

        L"فك الضغط هنا (H-ZIP)",
        L"فك الضغط إلى مجلد منفصل (H-ZIP)",
        L"إضافة إلى الأرشيف... (H-ZIP)",
        L"ضغط سريع إلى .7z (H-ZIP)",
        L"ضغط سريع إلى .zip (H-ZIP)"
    };

    return lang == UiLanguage::English ? kEnglish : kArabic;
}

} // namespace hzip::i18n
