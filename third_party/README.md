# third_party

## Windows — VLC SDK libVLC 3.0.x

Распаковать/скопировать VLC SDK (например, из `vlc-3.0.16-win64.zip`) в:

```
third_party/windows/vlc/
├── include/   # заголовки libvlc: libvlc.h, libvlc_media.h, ... и plugins/
└── lib/       # libvlc.lib, libvlccore.lib, libvlc.dll, libvlccore.dll, plugins/
```
- include: `third_party/windows/vlc/include`
- libs:    `third_party/windows/vlc/lib/libvlc.lib`, `libvlccore.lib`

Для запуска приложения дополнительно нужны `libvlc.dll`, `libvlccore.dll` и
каталог `plugins/` из `third_party/windows/vlc/lib` (доступны по `PATH` или
рядом с исполняемым файлом при распространении).




