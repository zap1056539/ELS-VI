![ELS VI · Emergency Lighting System](media/ELS-VI.jpg)

# ELS VI · Emergency Lighting System

**1.3.1 · aguila130 · Windows x64 · Tequila · Story mode**

[Download the installer (ZIP)](https://github.com/zap1056539/ELS-VI/raw/refs/heads/main/dist/ELS-VI-1.3.1-Tequila-ES419.zip) · [Releases](https://github.com/zap1056539/ELS-VI/releases) · [Quick start](QUICKSTART-EN.txt) · [Full manual](MANUAL-EN.txt) · [SHA-256](dist/SHA256SUMS.txt) · [Español](#español)

Choose how each patrol car lights up. ELS VI remembers a lighting profile per vehicle model and applies it when you switch on the lightbar with **Q** in 6LS. You can change it while driving. The number row above the letters stays free for the sirens.

> **Experimental.** The mod was tested with a simulated bridge. Windows and in-game behavior still need to be confirmed. The cover is AI-generated artwork. The tool screenshots show simulated data.

## Requirements

- Windows x64 and game build 1.0.2.1, story mode only
- Tequila in `D:\Tequila` with its `plugins` folder (the path is fixed)
- A ViceHook bridge that is compatible with VISE
- [6LS](https://github.com/LPDFRMOD/6LS), installed separately, for the Q key and the sirens

## Installation

1. Close the game and Tequila, including its tray icon.
2. Extract the whole **ZIP** into a new folder. Keep the `archivos` folder next to `Instalar.exe`.
3. Run `Instalar.exe`, select **Install / Update**, then **Verify**. The mod is installed as `D:\Tequila\plugins\ELSVI.asi`.

The installer and the module are not signed by a publisher, so Windows may show a warning. You can compare the download with the [SHA-256 list](dist/SHA256SUMS.txt).

## First drive

1. Get into the driver's seat of a patrol car and turn on **Num Lock**.
2. Press **Num 2**, then switch on the lightbar with **Q**. The Traffic profile also requests the hazard lights if both turn signals are free.
3. Switch the lightbar off and on again. The same model remembers its profile.

ELS VI follows the actual state of the lightbar, so a controller works too. If the lightbar was already on when you got in, choose a profile or switch it off and on. **Num 0** hands control back to 6LS without turning off the lightbar.

## Controls

| Key | Function |
| --- | --- |
| Num 1 · Response | Lightbar only |
| Num 2 · Traffic | Lightbar and hazard lights |
| Num 3 · Scene | Lightbar, high beams and fog lights |
| Num 4 · Reinforcement | Lightbar and auxiliary lights with a confirmed reading and a Visible mark |
| Num 5 / 6 / 7 | Hazard lights, high beams or fog lights |
| Num 8 / 9 | Cabin light or confirmed auxiliary lights |
| Num − / + | Left or right turn signal |
| Num 0 / * / ÷ | Release controls, toggle the automatic link or show help |
| Ctrl + F8 / Ctrl + End | Open the light lab or release all controls |

Which lights are available depends on the vehicle. Open `Controles.html` in your browser for an interactive, printable key guide.

![ELS VI numpad guide](media/controles.png)

## Languages

The in-game interface, the installer and both HTML pages are available in **English, Spanish, German, French and Portuguese**. They follow your Windows or browser language and use English for any other language.

> The 1.3.1 ZIP linked above was built before this change and is still in Spanish. Until a new package is published, build the multilingual version [from source](#building-from-source).

To choose another language, use the button at the top right of the installer before you select **Install / Update**. You can also create `D:\Tequila\ELSVI\Language.txt` with `en`, `es`, `de`, `fr` or `pt`, then reopen the lab with **Ctrl + F8**.

Folder names such as `Informes` and the values inside the JSON reports stay in Spanish in every language. They are part of the file format, so old and new reports remain compatible.

## Light lab and reports

Park, switch off lightbar and siren, then press **Ctrl + F8** and **Ctrl + Home**. ELS VI checks 27 light group identifiers and tests the ones that can be safely returned to normal. A reading alone does not tell you which physical lamp changed. Press **Right** if you saw a change or **Left** if you did not, and **End** to save.

Open `Ver-informes.html` in your browser and choose reports from `D:\Tequila\ELSVI\Informes`. The files never leave your computer. The viewer compares vehicle models and can save a set of reports for you to share.

![ELS VI report viewer with a simulated example](media/informes.png)

## Updating and removing

The installer recognizes the original 1.0.0 to 1.3.0 modules (`LeonidaLuces.asi`) and backs them up before updating. Do not load both modules at the same time. **Restore** brings back a verified backup. **Uninstall** removes only the recognized `ELSVI.asi`. Your 6LS settings, other mods, VODKA and savegames are not touched.

The installer only recognizes the exact `ELSVI.asi` it was built with. If you switch between the published ZIP and your own build, uninstall with the matching installer first.

## Building from source

You need Python 3 and Zig 0.14.1.

```sh
cd Fuentes
python compilar.py path/to/zig
python verificar_idiomas.py
```

The result is in `Fuentes/salida`. `verificar_idiomas.py` checks that every text is translated. To add a language or fix a text, edit `Fuentes/lab/lang.h`, `Fuentes/installer/idiomas.h` and the text lists in the two HTML files. Tests and technical notes are in [FUENTES.md](Fuentes/FUENTES.md) (Spanish).

## Credits

Created by **aguila130**. See [credits and terms of use](CREDITOS.md) and the [gallery](dist/ELS-VI-Galeria-1.3.1.zip). ELS VI is an independent community add-on. No game files, launchers or other mods are included.

---

## Español

<details>
<summary><b>Leer en español</b></summary>

Elige cómo se ilumina cada patrulla. ELS VI recuerda el perfil por modelo y lo aplica cuando enciendes la torreta con **Q** en 6LS. Puedes cambiarlo sobre la marcha. La fila superior del teclado sigue disponible para las sirenas.

**Versión experimental.** Las pruebas se hicieron con un puente simulado. Queda pendiente la validación en Windows y en el juego. La portada es una ilustración generada con IA.

### Instalación

1. Necesitas el juego 1.0.2.1 en modo historia, Tequila en `D:\Tequila` con su carpeta `plugins`, un puente de ViceHook compatible con VISE y [6LS](https://github.com/LPDFRMOD/6LS) instalado por separado.
2. Cierra el juego y Tequila. Extrae el **ZIP** en una carpeta nueva y mantén `archivos` junto a `Instalar.exe`. El instalador y el módulo no tienen firma de editor.
3. Abre el instalador, elige **Instalar / Actualizar** y después **Verificar**.
4. Toma el volante, activa **Bloq Num**, pulsa **Num 2** y enciende con **Q**.

### Controles

| Tecla | Función |
| --- | --- |
| Num 1 · Respuesta | Solo torreta |
| Num 2 · Tránsito | Torreta e intermitentes |
| Num 3 · Escena | Torreta, luces altas y faros de niebla |
| Num 4 · Refuerzo | Torreta y auxiliares con lectura confirmada y marca Visible |
| Num 5 / 6 / 7 | Intermitentes, luces altas o niebla |
| Num 8 / 9 | Cabina o auxiliares confirmados |
| Num − / + | Direccional izquierda o derecha |
| Num 0 / * / ÷ | Liberar controles, alternar el enlace o mostrar ayuda |
| Ctrl + F8 / Ctrl + Fin | Abrir el laboratorio o soltar los controles |

### Idioma

La interfaz sigue el idioma de Windows. Está disponible en español, inglés, alemán, francés y portugués. Para usar siempre español, elige **Español** en el instalador o escribe `es` en `D:\Tequila\ELSVI\Language.txt`. El ZIP 1.3.1 publicado es anterior a este cambio y solo incluye español.

[Manual completo](LEEME.txt) · [Teclado en PDF](dist/ELS-VI-Controles.pdf) · [Código y pruebas](Fuentes/FUENTES.md) · [Créditos y condiciones de uso](CREDITOS.md)

</details>
