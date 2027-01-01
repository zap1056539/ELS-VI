# ELS VI 1.3.1 · Iluminación nativa

El paquete incluye el código C11 del módulo y del instalador. El visor es un solo HTML con su código incluido. No necesitas compilar para instalar esta versión.

## Compilación

Desde el directorio Fuentes con Python 3 y Zig 0.14.1, ejecuta «python compilar.py» o proporciona como argumento la ruta del ejecutable Zig. La carpeta salida contiene el nuevo Instalar.exe y su correspondiente archivos/ELSVI.asi. El EXE verifica exactamente el módulo que se compiló junto con él. No mezcles binarios de distintas compilaciones.

## Pruebas independientes

En Linux, desde Fuentes y después de compilar el módulo puedes ejecutar las siguientes pruebas.

~~~sh
gcc -std=c11 -Wall -Wextra -Werror lab/test_engine.c -lm -o salida/test_engine
./salida/test_engine salida/ejemplo-simulado.json
gcc -std=c11 -Wall -Wextra -Werror lab/test_bridge.c -lm -o salida/test_bridge
./salida/test_bridge
gcc -std=c11 -Wall -Wextra -Werror lab/test_auto.c -lm -o salida/test_auto
./salida/test_auto
./salida/test_auto --cancelar
./salida/test_auto --sin-control
./salida/test_auto --reservado
gcc -std=c11 -Wall -Wextra -Werror lab/test_history.c -lm -o salida/test_history
./salida/test_history salida/ejemplo-simulado.json
gcc -std=c11 -Wall -Wextra -Werror lab/test_presets.c -lm -o salida/test_presets
./salida/test_presets
gcc -std=c11 -Wall -Wextra -Werror lab/test_favorites.c -lm -o salida/test_favorites
./salida/test_favorites
gcc -std=c11 -Wall -Wextra -Werror lab/test_link.c -lm -o salida/test_link
./salida/test_link
gcc -std=c11 -Wall -Wextra -Werror installer/pruebas_instalador.c -o salida/pruebas_instalador
./salida/pruebas_instalador salida/archivos/ELSVI.asi
~~~

## Idiomas

El texto en español es la clave de cada traducción. El módulo usa lab/lang.h, el instalador installer/idiomas.h y las páginas HTML incluyen sus propias listas. lab/langid.h define los idiomas comunes. Ejecuta «python verificar_idiomas.py» después de cambiar un texto. Comprueba que existan todas las traducciones y que coincidan los marcadores de formato. Para ejecutar las pruebas en otro idioma, agrega por ejemplo -DLL_LANG=LANG_DE.

Los informes JSON conservan siempre sus valores en español, porque lab/history.h los vuelve a leer. No uses tr() en report().

## Enlace y controles

El archivo lab/link.h detecta el cambio de la torreta nativa apagada a encendida. Q acelera la lectura. El módulo no bloquea esa tecla ni genera entradas de teclado. El estado de la torreta también puede cambiar por un mando u otro controlador. El primer encendido detectado debe permanecer activo durante la confirmación. Al entrar en un vehículo que ya tenía la torreta encendida, el módulo espera una elección explícita o el siguiente encendido. No se necesita abrir el panel. El enlace lee el estado en intervalos y devuelve los grupos adquiridos cuando se apaga la torreta, cambia el vehículo, se pierde el foco o se cancela el control. La única escritura de patrón se hace con una torreta ya encendida y un patrón previo conocido. Si un controlador externo cambia el patrón, no se vuelve a imponer el anterior. No se envían órdenes de audio.

El teclado numérico usa los códigos VK_NUMPAD0 a VK_NUMPAD9 y los operadores de Windows. La elección de Num 1 a 4 se registra en lab/favorites.h por identificador de modelo. Solo se aceptan valores de 1 a 4 en archivos con formato propio, sin redirecciones ni enlaces. Las luces individuales son temporales. Los perfiles enlazados se permiten en movimiento. Las pruebas manuales y automáticas mantienen las comprobaciones de parada.

El archivo lab/patrol.h implementa el recorrido y los controles mantenidos. Ctrl + Inicio solicita el ciclo automático para cada unidad conducida mientras esté abierto el panel. Ctrl + Enter conserva una orden sobre un grupo hasta liberarla, sin repetirla cada cuadro. Los JSON usan el esquema ELSVI/1 y añaden recorrido, pruebasAutomaticas y automatico. El visor también acepta y exporta grupos ELSVI/Lote1.

El modo manual anterior en lab/presets.h selecciona grupos usando la respuesta del vehículo y, si existen, las observaciones previas. Ctrl + F10 solicita Respuesta o libera el perfil. Ctrl + F11 recorre los perfiles. Durante la elección se comprueban la identidad del conductor, la velocidad, la ocupación de los canales y la disponibilidad de las funciones de control. Solo se pide un patrón. Los patrones propuestos para cada caso son decisiones de diseño. No representan identificaciones de LED ni patrones visuales certificados.

El lector de lab/history.h toma hasta 12 archivos recientes por modelo de menos de 24 KiB cada uno. Si la enumeración supera 2048 coincidencias se omite el historial. No se lee el disco en cada cuadro. Los registros nuevos añaden perfil, informesPrevios y uso. No se reutilizan las solicitudes de un perfil como observaciones visuales. Se conserva por separado la marca explícita más reciente y la última prueba de lectura admisible de cada grupo. Desde la versión 1.2, las capturas sin pruebas se guardan con prefijo Perfil o Lectura para evitar que desplacen las pruebas del historial.

Los ensayos usan datos simulados. Comprueban la selección y restauración del patrón, el estado de los grupos, la detección de vehículos, el temporizador, las entradas, el informe, la política de instalación y el lector de archivos PE. El ensayo de interfaz valida las coordenadas de las llamadas al panel a resolución simulada de 3840 × 2160. No se han probado el sistema de archivos real de Windows ni las luces de las patrullas dentro de Tequila.

## Actualización y datos locales

La versión 1.3.1 se instala como ELSVI.asi. Conserva lectura de informes y preferencias del laboratorio 1.0.0 a 1.3.0. El instalador detecta ambas rutas de módulo para evitar cargas duplicadas. Comprueba las huellas de las versiones admitidas y recupera el nombre que corresponde a cada versión al restaurar. El código de compatibilidad conserva las denominaciones anteriores por este motivo.

## Alcance y referencias

El módulo usa la interfaz de complementos ASI de ViceHook que ofrece el puente de VISE. Solo se llaman funciones de juego desde la rutina del módulo o durante la devolución de control previa a la recarga. No se usan direcciones de memoria del juego ni se cambian sus archivos. La única orden sobre una torreta encendida es una selección temporal de un patrón disponible, si se reconoce el previo. Con la torreta apagada se puede solicitar el grupo aislado durante una prueba o mantenerlo activo hasta la devolución del control. Esta ruta es experimental. No hay una prueba visual automática.

- [ViceHook, tabla de funciones de iluminación y nivel de evidencia](https://github.com/0x000NULL/vicehook/blob/v0.39.0/data/native-names.json#L28307-L28498). Las funciones de forzado y liberación son inferidas. La consulta de existencia y de encendido cuenta con ensayos del proyecto en algunos canales.
- [ViceHook, declaración de las funciones públicas](https://github.com/0x000NULL/vicehook/blob/v0.39.0/sdk/inc/main.h) y [representación de referencias](https://github.com/0x000NULL/vicehook/blob/v0.39.0/sdk/inc/types.h). Se incluyen declaraciones reducidas y una lista de importaciones. El código de implementación de ViceHook no forma parte del paquete.
- [VISE, compatibilidad con ViceHook](https://github.com/letilav0/VISE/tree/0af807cc05016d22a48ec200f4cab61e0a8522c5/compat/vicehook) y [catálogo de grupos de luz](https://github.com/letilav0/VISE/blob/0af807cc05016d22a48ec200f4cab61e0a8522c5/docs/re-deep/vehicle-paints-cosmetics-1.0.2.1.md#L225-L253).
- [6LS 1.5.2, selección de patrones](https://github.com/LPDFRMOD/6LS/blob/v1.5.2/src/game.cpp#L347-L357) y [LPDFR 0.9.8, cinco identificadores](https://github.com/LPDFRMOD/LPDFR/blob/v0.9.8/src/elights.cpp#L25-L29). [ViceNativeELS, posible coincidencia del quinto con el primero](https://github.com/paulohenriquekavasouza/vicenativeels/blob/9b40ddfda884134e88c8093d60f81bdeb321e746/src/main.cpp#L230-L236).
- [Ultimate Lighting Controller](https://github.com/Flohhhhh/ultimate-lighting-controller) fue una referencia para la idea de identificar grupos de luces por vehículo. El laboratorio es independiente. No se distribuyen scripts, texturas ni sonidos de ULC, 6LS, LPDFR o GTA.

## Créditos

ViceHook SDK, Ethan Aldrich, licencia MIT. Las denominaciones e identificadores usados como referencia corresponden a la documentación de ViceHook y a GTA VI NativeDB de ScriptHook VI, bajo [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Se seleccionaron entradas del catálogo y se adaptaron sus rótulos para el panel en español. Revisa Licencias/ViceHook-NOTICE.md, Licencias/ViceHook.txt y los avisos de compilación de Zig y MinGW. Las marcas pertenecen a sus titulares.
