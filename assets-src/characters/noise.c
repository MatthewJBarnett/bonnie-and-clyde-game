// value-gradient noise and cell noise for the texture scripts, two threads
#include <math.h>
#include <pthread.h>
typedef struct{const float*p;float*o;long a,b;int s,k;}J;
static inline unsigned hh(int i,int j,int k,int s){unsigned n=i*374761393u+j*668265263u+k*2147483647u+s*1274126177u;n=(n^(n>>13))*1274126177u;n=(n^(n>>16))*2246822519u;return n^(n>>15);}
static inline float h1(int i,int j,int k,int s){return (hh(i,j,k,s)&0xffffff)/16777215.f;}
static void*nz(void*v){J*q=v;for(long n=q->a;n<q->b;n++){float x=q->p[n*3],y=q->p[n*3+1],z=q->p[n*3+2];int i=floorf(x),j=floorf(y),k=floorf(z);float a=x-i,b=y-j,c=z-k,u=a*a*a*(a*(a*6-15)+10),w=b*b*b*(b*(b*6-15)+10),t=c*c*c*(c*(c*6-15)+10),r=0;
 for(int d=0;d<8;d++){int e=d&1,f=(d>>1)&1,g=d>>2;unsigned h=hh(i+e,j+f,k+g,q->s);float gx=((h&1023)/511.5f-1),gy=(((h>>10)&1023)/511.5f-1),gz=(((h>>20)&1023)/511.5f-1);r+=(e?u:1-u)*(f?w:1-w)*(g?t:1-t)*(gx*(a-e)+gy*(b-f)+gz*(c-g));}q->o[n]=r*1.55f;}return 0;}
static void*wy(void*v){J*q=v;for(long n=q->a;n<q->b;n++){float x=q->p[n*3],y=q->p[n*3+1],z=q->p[n*3+2];int i=floorf(x),j=floorf(y),k=floorf(z);float d1=9,d2=9,id=0;for(int a=-1;a<2;a++)for(int b=-1;b<2;b++)for(int c=-1;c<2;c++){int I=i+a,Y=j+b,K=k+c;unsigned h=hh(I,Y,K,q->s);float X=I+(h&1023)/1023.f-x,YY=Y+((h>>10)&1023)/1023.f-y,Z=K+((h>>20)&1023)/1023.f-z,d=X*X+YY*YY+Z*Z;if(d<d1){d2=d1;d1=d;id=h1(I,Y,K,q->s+3);}else if(d<d2)d2=d;}q->o[n*3]=sqrtf(d1);q->o[n*3+1]=sqrtf(d2);q->o[n*3+2]=id;}return 0;}
static void go(void*(*f)(void*),const float*p,long n,int s,float*o){pthread_t t[2];J j[2];for(int i=0;i<2;i++){j[i]=(J){p,o,n*i/2,n*(i+1)/2,s,0};pthread_create(t+i,0,f,j+i);}for(int i=0;i<2;i++)pthread_join(t[i],0);}
void noise(const float*p,long n,int s,float*o){go(nz,p,n,s,o);} void cells(const float*p,long n,int s,float*o){go(wy,p,n,s,o);}
