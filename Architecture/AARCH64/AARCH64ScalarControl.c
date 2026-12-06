#include "Includes/AARCH64ScalarControl.h"

static uint64_t Mask(unsigned w)
{
    return w==64?UINT64_MAX:(UINT64_C(1)<<w)-1;
}

static uint64_t SX(uint64_t x,unsigned w)
{
    uint64_t s=UINT64_C(1)<<(w-1);
    return ((x&Mask(w))^s)-s;
}

static uint64_t ROR(uint64_t x,unsigned r,unsigned w)
{
    x&=Mask(w);
    r%=w;
    return r?((x>>r)|(x<<(w-r)))&Mask(w):x;
}

static int Cond(unsigned f,unsigned c)
{
    unsigned n=!!(f&8),z=!!(f&4);
    unsigned carry=!!(f&2),v=!!(f&1);
    int a;

    switch(c>>1) {
        case 0:a=z;break;
        case 1:a=carry;break;
        case 2:a=n;break;
        case 3:a=v;break;
        case 4:a=carry&&!z;break;
        case 5:a=n==v;break;
        case 6:a=!z&&(n==v);break;
        default:a=1;break;
    }

    return ((c&1)&&c!=15)?!a:a;
}

static int Read(const AARCH64CPUState *s,
    unsigned r,unsigned w,int sp,uint64_t *v)
{
    return AARCH64CPUStateReadGPR(s,r,w,
        sp?AARCH64_GPR31_IS_SP:
        AARCH64_GPR31_IS_ZERO,v)==0;
}

static int Write(AARCH64CPUState *s,
    unsigned r,unsigned w,int sp,uint64_t v)
{
    return AARCH64CPUStateWriteGPR(s,r,w,
        sp?AARCH64_GPR31_IS_SP:
        AARCH64_GPR31_IS_ZERO,v)==0;
}

static unsigned Flags(uint64_t a,uint64_t b,
    uint64_t r,unsigned w,int sub)
{
    uint64_t sign=UINT64_C(1)<<(w-1);

    a&=Mask(w);
    b&=Mask(w);
    r&=Mask(w);

    unsigned n=!!(r&sign),z=r==0;
    unsigned c=sub?a>=b:r<a;
    unsigned v=sub
        ?!!((a^b)&(a^r)&sign)
        :!!((~(a^b))&(a^r)&sign);

    return (n<<3)|(z<<2)|(c<<1)|v;
}

static int Logical(uint32_t e,unsigned w,uint64_t *v)
{
    unsigned n=(e>>22)&1;
    unsigned r=(e>>16)&63;
    unsigned s=(e>>10)&63;

    if(w==32&&n)return 0;

    unsigned p=(n<<6)|((~s)&63);
    int len=-1;

    for(unsigned i=0;i<7;i++)
        if(p&(1u<<i))len=(int)i;

    if(len<1)return 0;

    unsigned size=1u<<len;

    if(size>w)return 0;

    unsigned ones=(s&(size-1))+1;

    if(ones==size)return 0;

    uint64_t part=ROR(Mask(ones),r&(size-1),size);

    *v=0;

    for(unsigned i=0;i<w;i+=size)
        *v|=part<<i;

    return 1;
}

AARCH64ScalarStatus AARCH64ScalarControlExecute(
    AARCH64CPUState *cpu,uint32_t e)
{
    if(!cpu||cpu->exception.pending||
        (cpu->pc&3)||cpu->pc>UINT64_MAX-4)
        return AARCH64_SCALAR_INVALID;

    AARCH64CPUState s=*cpu;

    unsigned w=(e>>31)?64:32;
    unsigned rd=e&31,rn=(e>>5)&31,rm=(e>>16)&31;
    unsigned op=(e>>29)&3;

    uint64_t a=0,b=0,r=0,next=s.pc+4;

    if((e&0x1f800000u)==0x11000000u) {

        unsigned sub=(e>>30)&1;
        unsigned flags=(e>>29)&1;

        b=(e>>10)&4095;
        if((e>>22)&1)b<<=12;

        if(!Read(&s,rn,w,1,&a))goto invalid;

        r=(sub?a-b:a+b)&Mask(w);

        if(flags)s.nzcv=Flags(a,b,r,w,sub);

        if(!Write(&s,rd,w,!flags,r))goto invalid;

    } else if((e&0xff000010u)==0x54000000u) {

        if(Cond(s.nzcv,e&15))
            next=s.pc+SX((e>>5)&0x7ffff,19)*4;

    } else if((e&0x7e000000u)==0x34000000u) {

        if(!Read(&s,rd,w,0,&a))goto invalid;

        if((a!=0)==((e>>24)&1))
            next=s.pc+SX((e>>5)&0x7ffff,19)*4;

    } else if((e&0x7e000000u)==0x36000000u) {

        unsigned bit=((e>>31)<<5)|((e>>19)&31);

        if(!Read(&s,rd,64,0,&a))goto invalid;

        if(((a>>bit)&1)==((e>>24)&1))
            next=s.pc+SX((e>>5)&0x3fff,14)*4;

    } else if((e&0x1f000000u)==0x10000000u) {

        uint64_t imm=SX(
            (((e>>5)&0x7ffff)<<2)|((e>>29)&3),21);

        r=(e>>31)
            ?(s.pc&~UINT64_C(4095))+(imm<<12)
            :s.pc+imm;

        if(!Write(&s,rd,64,0,r))goto invalid;

    } else if((e&0x1f800000u)==0x12800000u) {

        unsigned shift=((e>>21)&3)*16;

        if(op==1||shift>=w)goto invalid;

        b=(uint64_t)((e>>5)&65535)<<shift;

        if(op==0)r=~b;
        else if(op==2)r=b;
        else {
            if(!Read(&s,rd,w,0,&a))goto invalid;
            r=(a&~(UINT64_C(65535)<<shift))|b;
        }

        if(!Write(&s,rd,w,0,r))goto invalid;

    } else if((e&0x1f800000u)==0x12000000u) {

        if(!Logical(e,w,&b))goto invalid;
        if(!Read(&s,rn,w,0,&a))goto invalid;

        r=op==1?a|b:op==2?a^b:a&b;
        r&=Mask(w);

        if(op==3)
            s.nzcv=((r>>(w-1))<<3)|((r==0)<<2);

        if(!Write(&s,rd,w,op!=3,r))goto invalid;

    } else if((e&0x1f000000u)==0x0a000000u) {

        unsigned shift=(e>>22)&3;
        unsigned amount=(e>>10)&63;

        if(amount>=w)goto invalid;

        if(!Read(&s,rn,w,0,&a)||
           !Read(&s,rm,w,0,&b))goto invalid;

        if(shift==0)b<<=amount;
        else if(shift==1)b>>=amount;
        else if(shift==2) {
            if(amount) {
                unsigned sign=(b>>(w-1))&1;
                b>>=amount;
                if(sign)b|=Mask(amount)<<(w-amount);
            }
        } else b=ROR(b,amount,w);

        if((e>>21)&1)b=~b;

        r=op==1?a|b:op==2?a^b:a&b;
        r&=Mask(w);

        if(op==3)
            s.nzcv=((r>>(w-1))<<3)|((r==0)<<2);

        if(!Write(&s,rd,w,0,r))goto invalid;

    } else if((e&0x3fe00800u)==0x1a800000u) {

        if(!Read(&s,rn,w,0,&a)||
           !Read(&s,rm,w,0,&b))goto invalid;

        if(Cond(s.nzcv,(e>>12)&15))r=a;
        else {
            if((e>>30)&1)b=~b;
            r=b+((e>>10)&1);
        }

        if(!Write(&s,rd,w,0,r))goto invalid;

    } else if((e&0xfc000000u)==0x94000000u) {

        s.x[30]=next;
        next=s.pc+SX(e&0x03ffffff,26)*4;

    } else if(
        (e&0xfffffc1fu)==0xd61f0000u||
        (e&0xfffffc1fu)==0xd63f0000u||
        (e&0xfffffc1fu)==0xd65f0000u) {

        if(rn==31)goto invalid;

        next=s.x[rn];

        if((e&0xfffffc1fu)==0xd63f0000u)
            s.x[30]=s.pc+4;

    } else return AARCH64_SCALAR_UNSUPPORTED;

    if(next&3)goto invalid;

    s.pc=next;
    *cpu=s;

    return AARCH64_SCALAR_OK;

invalid:
    return AARCH64_SCALAR_INVALID;
}
