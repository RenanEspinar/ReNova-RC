"""Solo banco. APM por USB <-> Mission Planner TCP local. Copia SYS_STATUS al Nano B."""
import time,socket,serial,sys
from serial.tools import list_ports
from pymavlink.dialects.v20 import ardupilotmega as mav

def dato(msg):
    if msg.get_type()!='SYS_STATUS' or msg.get_srcComponent()!=1:
        return None
    v=msg.voltage_battery
    p=msg.battery_remaining
    if not 10000<=v<=17500:
        return b'V0,-1\n'
    return f'V{v},{p if 0<=p<=100 else -1}\n'.encode()

def puente(apm,nano,baud=115200,port=5760):
    if apm.upper()==nano.upper():
        raise ValueError('Selecciona dos puertos distintos')
    parser=mav.MAVLink(None)
    parser.robust_parsing=True
    with serial.Serial(apm,baud,timeout=.01,write_timeout=.5) as fc, serial.Serial(nano,115200,timeout=0,write_timeout=.5) as b, socket.socket() as srv:
        srv.bind(('127.0.0.1',port))
        srv.listen(1)
        srv.setblocking(False)
        print('Mission Planner > TCP > 127.0.0.1 >',port,flush=True)
        cli=None
        while True:
            data=fc.read(min(4096,fc.in_waiting or 1))
            if data:
                for msg in parser.parse_buffer(data) or []:
                    out=dato(msg)
                    if out:
                        b.write(out)
                        print('Bateria al Nano B',out.decode().strip(),flush=True)
            if cli is None:
                try:
                    cli,_=srv.accept()
                    cli.settimeout(.15)
                    cli.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1)
                    print('Mission Planner conectado')
                except BlockingIOError:
                    continue
            try:
                if data: cli.sendall(data)
                import select
                if select.select([cli],[],[],0)[0]:
                    buf=cli.recv(4096)
                    if not buf: raise ConnectionError()
                    fc.write(buf)
            except serial.SerialException:
                raise
            except OSError:
                cli.close()
                cli=None
                print('TCP cerrado. Puedes reconectar Mission Planner.')
if __name__=='__main__':
    for dev in list_ports.comports(): print(dev.device,dev.description)
    try:
        a=input('Puerto USB APM (ej. COM5): ').strip()
        b=input('Puerto USB Nano B (ej. COM7): ').strip()
        baud=int(input('Baudios APM [115200]: ') or 115200)
        puente(a,b,baud)
    except KeyboardInterrupt: pass
    except (ValueError,OSError) as exc: sys.exit('Revisa los puertos, monitores abiertos y cables. '+str(exc))
