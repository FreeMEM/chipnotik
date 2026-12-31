// Lee lo que escribe pruebas/v30.pacto y hace las mismas órdenes en el procesador de este ordenador (x86 de 64 bits), que las tiene iguales.
// Uso: cc -O1 -o compara pruebas/v30_de_verdad.c && ./v30 | ./compara
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
typedef struct { uint64_t r[8]; uint64_t f; } E;
int main(void){
  uint8_t *x=mmap(0,4096,PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
  char l[512]; long n=0,mal=0;
  while(fgets(l,sizeof l,stdin)){
    unsigned k,b[4],in[4],fi,out[4],fo,quita; // ax cx dx bx
    if(sscanf(l,"%u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u",&k,b,b+1,b+2,b+3,in,in+1,in+2,in+3,&fi,out,out+1,out+2,out+3,&fo,&quita)!=16) continue;
    uint8_t*p=x; unsigned op=b[0];
    static const uint8_t pre[]={0x53,0x48,0x8b,0x07,0x48,0x8b,0x4f,0x08,0x48,0x8b,0x57,0x10,0x48,0x8b,0x5f,0x18,0xff,0x77,0x20,0x9d};
    static const uint8_t pos[]={0x9c,0x8f,0x47,0x20,0x48,0x89,0x07,0x48,0x89,0x4f,0x08,0x48,0x89,0x57,0x10,0x48,0x89,0x5f,0x18,0x5b,0xc3};
    memcpy(p,pre,sizeof pre);p+=sizeof pre;
    if(op!=0x9e&&op!=0x9f) *p++=0x66;
    for(unsigned i=0;i<k;i++) *p++=b[i];
    memcpy(p,pos,sizeof pos);
    uint64_t e[5]={in[0],in[1],in[2],in[3],(fi&0x8d5)|0x202};
    ((void(*)(uint64_t*))x)(e);
    uint64_t a=e[0],c=e[1],d=e[2],rb=e[3],rf=e[4];
    n++;
    unsigned m=0x8d5&~quita;
    if((a&0xffff)!=out[0]||(c&0xffff)!=out[1]||(d&0xffff)!=out[2]||(rb&0xffff)!=out[3]||((rf^fo)&m)){
      if(mal++<15) printf("%02x %02x %02x %02x  ax %x cx %x dx %x bx %x f %x -> pacto %x %x %x %x f %x | real %x %x %x %x f %x\n",b[0],b[1],b[2],b[3],in[0],in[1],in[2],in[3],fi&0x8d5,out[0],out[1],out[2],out[3],fo&m,(unsigned)a&0xffff,(unsigned)c&0xffff,(unsigned)d&0xffff,(unsigned)rb&0xffff,(unsigned)rf&m);
    }
  }
  printf("%ld comparadas, %ld distintas\n",n,mal);
}
