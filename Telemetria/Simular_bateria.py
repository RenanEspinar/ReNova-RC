"""Prueba independiente del APM. Solo conectar al puerto del Nano B."""
import time,serial
from serial.tools import list_ports
for p in list_ports.comports():print(p.device,p.description)
port=input('SIMULACION. Solo COM del Nano B, con puente cerrado: ').strip()
with serial.Serial(port,115200,timeout=0) as b:
    time.sleep(3)
    for v,pct in [(15720,68),(14300,-1),(0,-1)]:
        print('SIMULADO',v,'mV',pct,'%')
        for i in range(6):
            b.write(f'V{v},{pct}\n'.encode())
            time.sleep(1)
print('Fin. Reinicia el puente para datos reales.')
