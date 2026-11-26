# H-ZIP — تطبيقات الحمزه (AlHamza Apps)

مدير أرشيف احترافي وفائق السرعة لنظام Windows (64-bit) مبني بلغة **C++20** و **CMake** وواجهة **Win32 + Direct2D** بالوضع الليلي (Dark Mode) مع دعم كامل للغة العربية (RTL) والإنجليزية (LTR).

## المزايا الرئيسية
- **محرك أصلي فائق السرعة:** مبني على مكتبة `bit7z` مع نواة `7-Zip-zstd` (`7z.dll`) لدعم `Zstandard (ZSTD)` و `LZMA2` و `Deflate` وتعدد الأنوية (`std::thread::hardware_concurrency()`) و `Large Pages`.
- **أوضاع السرعة:** Store، Ultra-Fast Zstd، Fast، Normal، Ultra LZMA2.
- **الصيغ المدعومة:**
  - ضغط وفك ضغط: `7z`, `ZIP`, `TAR`, `GZIP (.gz)`, `BZIP2 (.bz2)`, `XZ`, `ZSTD (.zst)`, `WIM`.
  - فك ضغط وتصفح: `RAR`, `RAR5`, `ISO`, `CAB`, `DMG`, `DEB`, `RPM`, `NSIS`, `ARJ`, `LZH`.
- **الأمان والتقسيم:** تشفير **AES-256** مع تشفير أسماء الملفات (`-mhe`) وتقسيم الأرشيفات (`100MB`, `500MB`, `1GB`, أو حجم مخصص).
- **الواجهة والتكامل:** وضع ليلي بالكامل (`#121216` / `#1C1C24`)، سحب وإفلات داخل وخارج البرنامج، نافذة تقدم حية بالسرعة (`MB/s`) وإيقاف مؤقت وإلغاء، قائمة كليك يمين في Windows، ووضع سطر الأوامر (`H-ZIP.exe a/x/t/l`).

## سطر الأوامر (CLI)
```powershell
H-ZIP.exe a -t7z -mx=ultra-zstd -mmt=0 -pSecret -mhe archive.7z .\MyFolder
H-ZIP.exe x archive.rar -o.\Output
H-ZIP.exe t archive.7z
H-ZIP.exe l archive.zip
```
