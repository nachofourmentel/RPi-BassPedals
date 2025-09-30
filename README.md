# 4MNTL - BassPedals


## Introducción

Instrumento musical a pedido. Inspirado en el Moog Taurus MkI, un famoso sintetizador de bajos, que permitía al ejecutante tocar notas pedales mientras ejecutaba con las manos otro instrumento, como una guitarra.

 Se encuentra fabricado artesanalmente en su totalidad. Estructuralmente es todo un diseño CAD, en donde algunas piezas fueron impresas en 3D, y otras encargadas. 

  En cuanto a la electrónica, esta compuesta por una Raspberry Pi, que ejecuta samples grabados en su memoria. 

  Posee bancos de memoria/presets y diferentes posibilidades de programación. 

  Es completamente standalone, por lo cual solo requiere conexión a 220vac.

### Características del instrumento
* Completamente standalone, alimentado por 220VAC y con salida de audio preamplificada.
* DAC 192KHZ @24bits
* 12 Notas ejecutables con el pie, con teclas extraídas de un organo.
* Ajuste de octavas.
* 20 Banks de sonido extraídos de una Moog Taurus MK2
* 6 Banks de sonidos polyfonicos, efectos y percusión.
* 3 Presets regrabables y almacenados en la memoria EEPROM.
* Rueda de ajuste de volumen con el pie.

### Sobre el contenido del repositorio
En el siguiente repositorio se encontrará *todo lo requerido para poder replicar el instrumento*, más allá del dispositivo de ejecucción que se utilice. En este caso es una pedalera de bajos de organo, pero puede ser cualquier tipo de interfaz.

El desarrollo de la interfaz esta basado en Arduino, pero se puede utilizar cualquier otro micro, ya que el funcionamiento esta basado en conexión serial.

*Todo el desarrollo es de código abierto y se comparten en este repositorio todos los scripts utilizados. No incluye los archivos .sf2, ya que los mismos son de creación propia mediante el sampleo del instrumento original, a partir del cual se recrearon los banks.*

## Software Necesario

* [Raspbian Lite](https://www.raspberrypi.com/software/operating-systems/)

Es el SO que corre en la raspberry PI headless. También funciona con una distribución desktop.

* [FluidSynth](https://www.fluidsynth.org/) 

FluidSynth is a real-time software synthesizer based on the SoundFont 2 specifications and has reached widespread distribution. FluidSynth itself does not have a graphical user interface, but due to its powerful API several applications utilize it and it has even found its way onto embedded systems and is used in some mobile apps.

* [ttymidi](http://www.varal.org/ttymidi/)

tymidi is a GPL-licensed program that allows external serial devices to interface with ALSA MIDI applications. The main motivation behind ttymidi was to make Arduino boards talk to MIDI applications without the need to use (or build) any extra hardware.

* [Polyphone](https://www.polyphone.io/)

Polyphone es un software gratuito y de código abierto para crear y editar instrumentos musicales a partir de muestras de audio, utilizando el formato SoundFont . Es compatible con las extensiones de archivo .sf2, .sf3, .sfz, .sfArk y .grandOrgue. Gracias al framework Qt con el que está desarrollado, es compatible con diferentes plataformas y cuenta con diversas traducciones. Más que un simple editor, Polyphone ha sido diseñado para gestionar eficientemente grandes conjuntos de instrumentos que manejan una gran cantidad de datos.

## Procedimiento

### Script de arduino.

El script corresponde al proyecto bass pedals, pero puede editarse y utilizarse a gusto. El mismo tiene 12 pines de entrada pull-down, para leer las notas activadas. No interpreta velocity, ya que son entradas discretas.

También hay una lectura analógica de un potenciometro en el pin A5 para poder controlar el volumen de la señal. Y además, diferentes pines encargados de la carga de presets, selección de octava, entre otros.

### Instalación ttymidi

Descargar con:

 `wget http://www.varal.org/ttymidi/ttymidi.tar.gz`

Descomprimir y editar el archivo Makefile, añadir `-lpthread`  al "all: " statement.

`Make y sudo make install`

Ejecutar con: 
`ttymidi -s /dev/ttyACM0 -b 115200 -v -n bassPedals`

-v: habilita el modo verbose, para ver en tiempo real el input de ese canal.
-b: setea los baudios, se recomienda 115200.
-s: define el dispositivo, previamente realizar `ls /dev/*` para poder ver todos los dispositivos USB conectados, entre los cuales debería estar el Arduino, en este caso.
-n: define el nombre para el controlador midi creado.

En este momento se debería testear que los mensajes midis son efectivamente interpretados.

### Fluidsynth

Instalación mediante

`sudo apt-get install fluidsynth`

Verificamos su correcta instalación

`fluidsynth --version`

Si esta instalado devolverá algo como:
>FluidSynth 2.3.2
Copyright (C) ...


**fluidsynth** carga automaticamente en el boot con *pulseaudio* y carga un archivo .sf3 por defecto. La idea sería reemplazar ese font directamente por el nuestro, respetando ese nombre

Podés reemplazar el soundfont por defecto:
>Ubicá el archivo /usr/share/sounds/sf3/default-GM.sf3.

O bien lo reemplazás con un link a tu propio .sf2/.sf3. Ejemplo:

`sudo mv /usr/share/sounds/sf3/default-GM.sf3 /usr/share/sounds/sf3/default-GM.sf3.bak`

`sudo ln -s /home/pi/soundfonts/mi_soundfont.sf2 /usr/share/sounds/sf3/default-GM.sf3`


Así, la próxima vez que arranque, Fluidsynth levantará tu soundfont, sin tocar nada más.


### Probar ttymidi + fluidsynth.

Vamos a probar el correcto funcionamiento de fluidsynth con el controlador midi mediante ALSA Connect. El mismo ya viene pre-instalado en Raspberry PI OS, porque forma parte del paquete **alsa-utils**.

**aconnect** es una herramienta de ALSA que permite conectar puertos MIDI virtuales y físicos en Linux. Con ella podés enlazar un teclado MIDI USB (entrada) con un sintetizador software como FluidSynth (salida), sin necesidad de hardware extra.

Ejemplo de uso:

`aconnect -o    # lista salidas MIDI (clientes)`

`aconnect -i    # lista entradas MIDI`

Ejemplo de salida típica:

>client 20: 'USB MIDI Keyboard' [type=kernel]
    0 'USB MIDI Keyboard MIDI 1'

> client 128: 'FluidSynth' [type=user]
    0 'Synth input port (FluidSynth:0)'

`aconnect 20:0 128:0   # conecta entrada 20:0 con salida 128:0`

*Probamos conectando fluidsynth con nuestro dispositivo midi propio.*

Si todo funciona bien, podemos pasar a automatizar este proceso, utilizando los scripts compartidos a continuación.

## Booteo al inicio

Vamos a utilizar tres scripts, el primero **wait-fs.sh** espera y verifica que FluidSynth se ejecutó correctamente luego ejecuta el segundo **start-midi.sh** se encarga de iniciar ttymidi en el puerto correspondiente y realizar la conexión con fluidsynth. El tercer script para ejecutar un servicio systemd para arrancar automáticamente al inicio.

### [*wait-fs.sh*](waitFS.sh) 
### [*start-midi.sh*](start-midi.sh)
### [*ttymidi.service*](ttymidi.service)


Copiar los scripts .sh al root de nuestro SO. Y luego servicio a su ubicación correspondiente.

`sudo mv ttymidi.service /etc/systemd/system/`

**Activar el servicio:**
sudo systemctl enable ttymidi.service
sudo systemctl start ttymidi.service
