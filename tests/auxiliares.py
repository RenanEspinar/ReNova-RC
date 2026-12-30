"""Prueba las funciones originales en el PC con entradas digitales simuladas."""
from pathlib import Path
from tempfile import TemporaryDirectory
from subprocess import run

root = Path(__file__).resolve().parents[1] / "firmware"
def funcion(nombre, firma):
    texto = (root / nombre / (nombre + ".ino")).read_text(encoding="utf-8")
    inicio = texto.index(firma)
    return texto[inicio:texto.index("\n}", inicio)+2]

codigo = """
#include <stdint.h>
#include <cassert>
typedef unsigned char byte;
struct {uint16_t ch[8];} m;
int mask;
int digitalRead(int p){return (mask>>p)&1;}
#define LOW 0
bool corte=false;
"""
codigo += funcion("Emisor_A_AUX","void auxiliares()") + "\n"
codigo += funcion("Receptor_B_AUX","bool validoAux(")
codigo += """
int main(){
  for(mask=0;mask<1024;mask++){
    corte=false;
    m.ch[2]=2000;
    for(int i=0;i<3;i++) auxiliares();
    assert(validoAux(m.ch));
    assert(m.ch[6]==(!(mask&8)?1900:!(mask&4)?1500:1000));
    if(corte){
      assert(m.ch[2]==1000);
      mask^=8;
      auxiliares();
      assert(m.ch[6]==1900);
      mask^=8;
    }
  }
}
"""
with TemporaryDirectory() as d:
    src = Path(d)/"test.cpp"
    src.write_text(codigo,encoding="utf-8")
    exe = Path(d)/"test"
    run(["g++","-std=c++11",str(src),"-o",str(exe)],check=True)
    run([str(exe)],check=True)
print("OK: 1024 máscaras de D0 a D9, validación de AUX y prioridad de corte.")
