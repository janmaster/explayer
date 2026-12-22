# third_party

Каталог для локального размещения сторонних библиотек. Содержимое каталога
(заголовки, `.lib`/`.dll`, плагины и т.п.) в репозиторий не коммитится —
в git хранятся только структура каталогов (`.gitkeep`) и этот файл.

## Windows — VLC SDK (libVLC 3.0.x, проверено на 3.0.16)

Распаковать/скопировать VLC SDK (например, из `vlc-3.0.16-win64.zip`) в:

```
third_party/windows/vlc/
├── include/   # заголовки libvlc: libvlc.h, libvlc_media.h, ... и plugins/
└── lib/       # libvlc.lib, libvlccore.lib, libvlc.dll, libvlccore.dll, plugins/
```

Именно эти пути использует `CMakeLists.txt`:
- include: `third_party/windows/vlc/include`
- libs:    `third_party/windows/vlc/lib/libvlc.lib`, `libvlccore.lib`

Для запуска приложения дополнительно нужны `libvlc.dll`, `libvlccore.dll` и
каталог `plugins/` из `third_party/windows/vlc/lib` (доступны по `PATH` или
рядом с исполняемым файлом при распространении).

## Linux

VLC SDK берётся из системных пакетов (через `pkg-config`, пакет `libvlc`):
`libvlc-dev` (Debian/Ubuntu) или `libvlc-devel` (Fedora). Содержимое этого
каталога для Linux не требуется.
