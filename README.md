# Mini Lector de Libros — ESP32-S3 + 4.2" e-Paper (SSD1683)

Un lector de libros minimalista para el módulo e-paper de 4.2" de WeAct Studio con ESP32-S3 DevKit C N16R8 (16MB Flash / 8MB PSRAM).

---

## Características

- **Pantalla:** 4.2" e-paper B/W, 400×300, SSD1683
- **Formato:** Libros en texto plano (.txt) almacenados en SPIFFS
- **Navegación:** 4 botones (Arriba, Abajo, OK, Atrás)
- **Pantallas:**
  - Splash
  - Biblioteca (lista de archivos .txt)
  - Lector con paginación y barra de progreso
  - Modo sueño (cualquier botón despierta)
- **Auto-sleep:** Apaga pantalla tras 2 min de inactividad
- **PSRAM:** Usada para buffers de texto

---

## Conexiones

| e-Paper | ESP32-S3 |
|---------|----------|
| CS      | GPIO 10  |
| SCK     | GPIO 12  |
| MOSI    | GPIO 11  |
| BUSY    | GPIO 3   |
| RST     | GPIO 46  |
| DC      | GPIO 9   |
| 3.3V    | 3.3V     |
| GND     | GND      |

**Botones:**
| Botón   | GPIO |
|---------|------|
| Arriba  | 0 (Boot) |
| Abajo   | 47  |
| OK      | 48  |
| Atrás   | 45  |

> ⚠️ Ajusta los pines en `src/Config.h` si tu cableado es diferente.

---

## Instalación

### 1. Requisitos

- [PlatformIO Core](https://docs.platformio.org/en/latest/core/) o **VS Code + PlatformIO Extension**
- Python 3.8+
- ESP32-S3 con USB CDC habilitado (el大多数 DevKit modernos lo soportan)

### 2. Compilar y subir

```bash
cd epaper-book-reader
pio run --target upload
```

### 3. Subir archivos de libros a SPIFFS

```bash
# Crear carpeta books/
mkdir -p books
# Copiar tus archivos .txt ahí
cp mi-libro.txt books/

# Subir a SPIFFS (partición de 2MB)
pio run --target uploadfs
```

O desde PlatformIO IDE: **PlatformIO → Upload Filesystem Image**

### 4. Monitor serie

```bash
pio device monitor
```

---

## Uso

```
[Splash] → [Biblioteca] ←→ [Lector]
                ↓
            [Dormir] ← (2 min inactivo o mantener [Atrás])

Biblioteca:
  [↑/↓]      Mover selección
  [OK]       Abrir libro
  [Atrás]    Refrescar lista

Lector:
  [↑]        Página anterior
  [↓]        Página siguiente
  [OK]       Saltar +10% adelante
  [Atrás]    Volver a biblioteca
  [Hold Atrás] Dormir
```

---

## Estructura del proyecto

```
epaper-book-reader/
├── platformio.ini
├── README.md
└── src/
    ├── main.cpp           # loop + state machine
    ├── Config.h           # pines, constantes
    ├── DisplayManager.h/.cpp  # pantalla e-paper
    ├── BookReader.h/.cpp  # paginación de .txt
    ├── FileManager.h/.cpp # listado SPIFFS
    └── ButtonManager.h/.cpp # debounce de botones
```

---

## Formato de libros

Usa archivos `.txt` en **codificación UTF-8 o ASCII**. Se recomienda:
- Capítulos separados por líneas en blanco
- Líneas de hasta ~60 caracteres (se ajustan automáticamente)
- Nombres de archivo sin caracteres especiales

**Conversión rápida de otros formatos:**

```bash
# EPUB → TXT
pip install ebooklib
python -c "
from ebooklib import epub
book = epub.read_epub('libro.epub')
for item in book.get_items():
    if item.get_type() == 9: # HTML
        print(item.get_content().decode('utf-8'))
" > libro.txt
```

---

## Personalización

### Cambiar timeout de sueño
```c
// src/Config.h
#define SLEEP_TIMEOUT_S 120   // segundos
```

### Cambiar pines
```c
// src/Config.h
#define BTN_UP_PIN     0
#define BTN_DOWN_PIN   47
// ...
```

### Usar SD Card en vez de SPIFFS
Cambia `FileManager.cpp` para usar `SD.h` + `SPI.begin()` en `SD_SCK`, etc., y ajusta `openFile()` en `BookReader.cpp`.

---

## Bibliotecas usadas

| Biblioteca | Versión | Uso |
|-----------|---------|-----|
| GxEPD2 | ^1.5.6 | Controlador e-paper SSD1683 |
| FS / SPIFFS | builtin | Almacenamiento interno |

---

## Solución de problemas

**La pantalla no responde:**
- Verifica conexiones SPI (CS, MOSI, SCK)
- Comprueba que DC y RST estén en los pines correctos
- Ajusta `display.init(115200, true, 50, false)` si ves ruido

**No aparecen libros:**
- Asegúrate de haber subido la imagen SPIFFS: `pio run --target uploadfs`
- Los archivos deben ser `.txt` y estar en `/books/`

**Memoria llena:**
- El N16R8 tiene 8MB PSRAM — aktívela en `platformio.ini` con `-DBOARD_HAS_PSRAM`
- Reduce `PAGE_LINES` en `Config.h` si necesitas menos buffer
