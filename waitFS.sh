#!/bin/bash
# wait-for-fluidsynth.sh - espera hasta que Fluidsynth aparezca en aconnect

LOGFILE="/home/pi/wait-fluidsynth.log"
echo "===== Esperando Fluidsynth ===== $(date)" | tee -a $LOGFILE

for i in $(seq 1 30); do
    if aconnect -l | grep -q "FLUID Synth"; then
        echo "Fluidsynth detectado." | tee -a $LOGFILE
        exit 0
    fi
    echo "Esperando Fluidsynth... ($i/30)" | tee -a $LOGFILE
    sleep 1
done

echo "Error: Fluidsynth no detectado después de 30 segundos." | tee -a $LOGFILE
exit 1

