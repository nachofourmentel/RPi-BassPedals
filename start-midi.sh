#!/bin/bash
LOGFILE="/home/pi/ttymidi.log"
echo "===== Arrancando ttymidi ===== $(date)" | tee -a $LOGFILE

TTYPATH="/usr/local/bin/ttymidi"
if [ ! -x "$TTYPATH" ]; then
    echo "Error: ttymidi no encontrado en $TTYPATH" | tee -a $LOGFILE
    exit 1
fi

# Lanzar ttymidi en background para poder continuar con el script
$TTYPATH -s /dev/ttyACM0 -b 115200 -n bassPedals &
TTYPID=$!
echo "ttymidi PID: $TTYPID" | tee -a $LOGFILE

sleep 1  # dar tiempo a ALSA para registrar el cliente

# Esperar a que Fluidsynth aparezca y conectar
for i in $(seq 1 30); do
    FLUID_CLIENT=$(aconnect -l | awk -F: '/FLUID Synth/{gsub(/client /,""); print $1}')
    BASS_CLIENT=$(aconnect -l | awk -F: '/bassPedals/{gsub(/client /,""); print $1}')

    if [ -n "$FLUID_CLIENT" ] && [ -n "$BASS_CLIENT" ]; then
        MIDI_OUT="${BASS_CLIENT}:0"
        FLUID_IN="${FLUID_CLIENT}:0"
        echo "Conectando $MIDI_OUT -> $FLUID_IN" | tee -a $LOGFILE

        if aconnect "$MIDI_OUT" "$FLUID_IN"; then
            echo "Conectado correctamente: bassPedals -> Fluidsynth" | tee -a $LOGFILE
            break
        else
            echo "Error: no se pudo conectar, reintentando..." | tee -a $LOGFILE
        fi
    fi

    echo "Esperando Fluidsynth..." | tee -a $LOGFILE
    sleep 1
done

# Mantener el script vivo mientras ttymidi corre
wait $TTYPID

