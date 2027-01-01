![ELS VI · Emergency Lighting System](media/ELS-VI.jpg)

# ELS VI · Emergency Lighting System

**1.3.1 · aguila130 · Windows x64 · Tequila · Modo historia · Español latino**

[Descargar el instalador en ZIP](https://github.com/zap1056539/ELS-VI/raw/refs/heads/main/dist/ELS-VI-1.3.1-Tequila-ES419.zip) · [Versiones / Releases](https://github.com/zap1056539/ELS-VI/releases) · [Teclado en PDF](dist/ELS-VI-Controles.pdf) · [English guide](QUICKSTART-EN.txt) · [SHA-256](dist/SHA256SUMS.txt)

Elige cómo se ilumina cada patrulla. ELS VI recuerda el perfil por modelo y lo aplica cuando enciendes la torreta con **Q** en 6LS. Puedes cambiarlo sobre la marcha. La fila superior del teclado sigue disponible para las sirenas.

**Versión experimental.** Las pruebas se hicieron con un puente simulado. Queda pendiente la validación en Windows y en el juego. La portada es una ilustración promocional generada con IA. Las imágenes de las herramientas corresponden a esta versión.

## Primer recorrido

1. Necesitas el juego 1.0.2.1 en modo historia, Tequila en `D:\Tequila` con su carpeta `plugins`, un puente de ViceHook compatible con VISE y [6LS](https://github.com/LPDFRMOD/6LS) instalado por separado para usar su tecla Q.
2. Cierra el juego y Tequila. Extrae el **ZIP del instalador** en una carpeta nueva. Mantén la carpeta `archivos` junto a `Instalar.exe`. El instalador y el módulo no tienen firma de editor.
3. Abre el instalador, elige **Instalar / Actualizar** y después **Verificar**. Se instala `D:\Tequila\plugins\ELSVI.asi`.
4. Toma el volante, activa **Bloq Num**, pulsa **Num 2** y enciende con **Q**. Si están libres ambas direccionales, el perfil Tránsito solicita las intermitentes. Apaga y vuelve a encender para comprobar que recuerda el modelo.

El enlace sigue el estado de la torreta. También responde si un mando la enciende. En una patrulla que ya tenía las luces encendidas, elige un perfil o apaga y vuelve a encender. **Num 0** devuelve los controles a 6LS sin apagar la torreta.

## Controles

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

![Guía del teclado numérico de ELS VI](media/controles.png)

## Laboratorio e informes

Detente, apaga torreta y sirena y pulsa **Ctrl + F8** y **Ctrl + Inicio**. Se revisan 27 identificadores de grupos y se prueban los disponibles que pueden devolverse al control normal. Una lectura de activación no permite identificar por sí sola un LED físico. Usa las flechas derecha e izquierda para marcar lo que viste y pulsa **Fin** para guardar.

Abre `Ver-informes.html` en tu navegador y selecciona los informes de `D:\Tequila\ELSVI\Informes`. Los archivos se procesan localmente. El visor compara modelos y permite compartir un lote a voluntad.

![Visor de ELS VI con un ejemplo simulado](media/informes.png)

## Actualización y respaldo

El instalador reconoce módulos originales de 1.0.0 a 1.3.0 y los respalda antes de actualizar. Evita cargar ambas versiones. **Restaurar** recupera una copia verificada y **Desinstalar** retira el módulo 1.3.1 reconocido. La configuración de 6LS, otros mods, VODKA y las partidas se conservan.

[Manual completo](LEEME.txt) · [Código y pruebas](Fuentes/FUENTES.md) · [Créditos y condiciones de uso](CREDITOS.md) · [Galería](dist/ELS-VI-Galeria-1.3.1.zip)

## English

ELS VI remembers an emergency lighting profile for each vehicle model. Switching on the lightbar in 6LS applies that profile. Select **Numpad 1–4** for Response, Traffic, Scene or Reinforcement. **Numpad 0** releases ELS controls. **Numpad /** displays the key guide. The available lights depend on each vehicle.

Use the [installable ZIP](https://github.com/zap1056539/ELS-VI/raw/refs/heads/main/dist/ELS-VI-1.3.1-Tequila-ES419.zip) with Windows x64, game build 1.0.2.1, Tequila at `D:\Tequila`, a VISE-compatible ViceHook bridge and a separate installation of 6LS for Q. The installer and UI are in Latin American Spanish. See the [English quick start](QUICKSTART-EN.txt) for instructions. This experimental build was tested in simulation. Windows and in-game verification remain pending. The cover is AI-generated artwork.

Independent community add-on. No game files, launchers or other mods are bundled.
