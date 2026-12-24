"""v15 generator and reference model, as run on 2026-12-24 (nandmath stage 1-4).
NOT standalone: it needs these names from the compute session, whose source was not kept:
Prog (NAND program builder with N, NOT, AND, OR, XOR, FA, umul, add2, sub2, smulu, orred, andred),
lib (C executor runbody(code int32[n][3], n, mem uint8): mem[c2] = 1 - (mem[c0] & mem[c1])),
pr, ReN, ImN, SS, failx (the RECIPX core program and its output addresses), refrec (reference for that core), ocv (one's complement to int).
"""
import numpy as np
M64 = 2**64 - 1
def enc(n): return n&M64 if n>=0 else (~(-n))&M64


def mux(G,s,ns,a,b): return G.N(G.N(s,a),G.N(ns,b))


def muxw(G,s,A,B):
    ns=G.NOT(s); return [mux(G,s,ns,a,b) for a,b in zip(A,B)]


def orr(G,L):
    L=list(L); return G.orred(L)


def part_valid_c(G,x,y,o):
    vy=G.AND(G.orred(y),G.NOT(G.andred(y)))
    up=G.orred(o[4:]); o3,o2,o1,o0=o[3],o[2],o[1],o[0]
    low=G.OR(G.AND(G.NOT(o3),G.OR(G.NOT(o2),G.AND(G.NOT(o1),G.NOT(o0)))),G.AND(o3,o2))
    return G.AND(vy,G.AND(G.NOT(up),low))


def zero_c(G,x): return G.OR(G.NOT(G.orred(x)),G.andred(x))


def padd_c(G,X,Y):
    (xx,xy,xo),(yx,yy,yo)=X,Y
    one64=[1]+[0]*63; z64=[0]*64
    vX=part_valid_c(G,xx,xy,xo); vY=part_valid_c(G,yx,yy,yo)
    zX=zero_c(G,xx); zY=zero_c(G,yx)
    ext=lambda o:o[:4]+[o[3]]
    ds=G.sub2(ext(yo),ext(xo))
    eqo=G.NOT(G.orred([G.XOR(xo[i],yo[i]) for i in range(4)]))
    Ygt=G.AND(G.NOT(ds[4]),G.NOT(eqo))
    t1=G.smulu(xx,yy); t2=G.smulu(yx,xy)
    s=G.add2(t1+[t1[-1]]*2,t2+[t2[-1]]*2); sg=s[129]
    nf=G.orred([G.XOR(s[i],sg) for i in range(63,129)])
    dd=G.umul(xy,yy); hi=G.orred(dd[64:128]); mx=G.andred(dd[:64])
    ffail=G.OR(G.OR(nf,hi),mx)
    sx=s[:64]; czero=zero_c(G,sx)
    SUM=[muxw(G,czero,z64,sx),muxw(G,czero,one64,dd[:64]),muxw(G,czero,z64,xo)]
    ZERO=[z64,one64,z64]
    res=[list(X[i]) for i in range(3)]
    def sel(c,W): 
        nonlocal res; res=[muxw(G,c,W[i],res[i]) for i in range(3)]
    sel(Ygt,Y); sel(eqo,SUM); sel(zY,X); sel(zX,Y); sel(G.AND(zX,zY),ZERO)
    fail=G.OR(G.OR(G.NOT(vX),G.NOT(vY)),G.AND(G.AND(G.NOT(zX),G.NOT(zY)),G.AND(eqo,ffail)))
    return res,fail


def tmul_c(G,A,B):
    (x1,y1,o1),(x2,y2,o2)=A,B
    z1=zero_c(G,x1); z2=zero_c(G,x2); nz=G.AND(G.NOT(z1),G.NOT(z2))
    s1,s2=x1[63],x2[63]; m1=[G.XOR(b,s1) for b in x1[:63]]; m2=[G.XOR(b,s2) for b in x2[:63]]
    pm=G.umul(m1,m2); sg=G.XOR(s1,s2)
    numovf=G.orred(pm[63:126])
    nx=[G.XOR(pm[i],sg) for i in range(63)]+[sg]
    dd=G.umul(y1,y2); denf=G.OR(G.orred(dd[64:128]),G.andred(dd[:64]))
    a4=o1[:4]; b4=o2[:4]; c=0; ssum=[]
    for j in range(5):
        a=a4[j] if j<4 else a4[3]; b=b4[j] if j<4 else b4[3]
        sbit,c=G.FA(a,b,c); ssum.append(sbit)
    p=G.AND(G.NOT(ssum[4]),G.AND(G.NOT(ssum[3]),G.OR(G.NOT(ssum[2]),G.AND(G.NOT(ssum[1]),G.NOT(ssum[0])))))
    n=G.AND(ssum[4],G.AND(ssum[3],ssum[2]))
    ordok=G.OR(p,n)
    fail=G.AND(nz,G.OR(numovf,G.OR(denf,G.NOT(ordok))))
    z64=[0]*64; one64=[1]+[0]*63
    ox=muxw(G,nz,nx,z64); oy=muxw(G,nz,dd[:64],one64); oo=muxw(G,nz,ssum[:4]+[0]*60,z64)
    return (ox,oy,oo),fail


def pmul_c(G,Zp,Wp):
    (za,zb),(wa,wb)=Zp,Wp
    vs=[part_valid_c(G,*p) for p in (za,zb,wa,wb)]
    valid=G.AND(G.AND(vs[0],vs[1]),G.AND(vs[2],vs[3]))
    T1,f1=tmul_c(G,za,wa); T2,f2=tmul_c(G,zb,wb); T3,f3=tmul_c(G,za,wb); T4,f4=tmul_c(G,zb,wa)
    nT2=([G.NOT(b) for b in T2[0]],T2[1],T2[2])
    re,fa=padd_c(G,T1,nT2); im,fb=padd_c(G,T3,T4)
    fail=G.OR(G.OR(G.NOT(valid),G.OR(G.OR(f1,f2),G.OR(f3,f4))),G.OR(fa,fb))
    return (re,im),fail


def neg4(G,o4):
    c=1; out=[]
    for j in range(4):
        sbit,c=G.FA(G.NOT(o4[j]),0,c); out.append(sbit)
    return out


def mag63(G,x): return [G.XOR(b,x[63]) for b in x[:63]]


def encsm(G,s,m): return [G.XOR(b,s) for b in m]+[s]


def sub5(G,a5,b5):
    c=1; out=[]
    for j in range(5):
        sbit,c=G.FA(a5[j],G.NOT(b5[j]),c); out.append(sbit)
    return out


def ord_ok5(G,s):
    p=G.AND(G.NOT(s[4]),G.AND(G.NOT(s[3]),G.OR(G.NOT(s[2]),G.AND(G.NOT(s[1]),G.NOT(s[0])))))
    n=G.AND(s[4],G.AND(s[3],s[2])); return G.OR(p,n)


def domminor(G,Pp,Qp,dom_neg,min_neg):
    (xP,yP,oP),(xQ,yQ,oQ)=Pp,Qp
    sP,sQ=xP[63],xQ[63]; z64=[0]*64; one64=[1]+[0]*63
    Dfail=yP[63]
    Dnum=encsm(G,G.XOR(sP,dom_neg),yP[:63]); Dden=mag63(G,xP)+[0]
    Dord=neg4(G,oP[:4])+[0]*60
    zQ=zero_c(G,xQ)
    m1=G.umul(mag63(G,xQ),yP[:63]); m2=G.umul(m1[:63],yP[:63])
    ovn=G.OR(G.orred(m1[63:126]),G.orred(m2[63:126]))
    Mnum=encsm(G,G.XOR(sQ,min_neg),m2[:63])
    mP=mag63(G,xP); sq=G.umul(mP,mP); ovq=G.orred(sq[64:126])
    den2=G.umul(sq[:64],yQ); ovd=G.OR(G.orred(den2[64:128]),G.andred(den2[:64]))
    a5=oQ[:4]+[oQ[3]]; b5=[0]+oP[:4]
    r5=sub5(G,a5,b5); ordok=ord_ok5(G,r5)
    Mfail=G.AND(G.NOT(zQ),G.OR(G.OR(ovn,ovq),G.OR(ovd,G.NOT(ordok))))
    Mout=[muxw(G,zQ,z64,Mnum),muxw(G,zQ,one64,den2[:64]),muxw(G,zQ,z64,r5[:4]+[0]*60)]
    return (Dnum,Dden,Dord),Dfail,Mout,Mfail


def reloc3(chunks,G,sub,inmap,base,s0=2000):
    chunks.append(np.array(G.code,dtype=np.int64).reshape(-1,np.array(G.code).shape[-1] if len(G.code) else 3)[:,:3].astype(np.int32) if len(G.code) else np.zeros((0,3),dtype=np.int32)); G.code=[]
    arr=np.array(sub.code,dtype=np.int64)[:,:3]
    lut=np.full(s0,-1,dtype=np.int64); lut[0]=0; lut[1]=1
    for k,v in inmap.items(): lut[k]=v
    m=np.where(arr>=s0,arr-s0+base,lut[np.minimum(arr,s0-1)]); assert (m>=0).all()
    chunks.append(m.astype(np.int32))
    return lambda a:int(a-s0+base) if a>=s0 else int(lut[a])


def recip_c(G,chunks,A,B):
    z64=[0]*64; one64=[1]+[0]*63
    vA=part_valid_c(G,*A); vB=part_valid_c(G,*B); zA=zero_c(G,A[0]); zB=zero_c(G,B[0])
    eqo=G.NOT(G.orred([G.XOR(A[2][i],B[2][i]) for i in range(4)]))
    ds=G.sub2(B[2][:4]+[B[2][3]],A[2][:4]+[A[2][3]]); gtAB=G.AND(ds[4],G.NOT(eqo))
    both=G.AND(zA,zB); eqcase=G.AND(G.AND(G.NOT(zA),G.NOT(zB)),eqo)
    adom=G.OR(zB,G.AND(G.NOT(zA),gtAB))
    Pp=[muxw(G,adom,A[f],B[f]) for f in range(3)]; Qp=[muxw(G,adom,B[f],A[f]) for f in range(3)]
    D,Dfail,M,Mfail=domminor(G,Pp,Qp,G.NOT(adom),adom)
    inmap={}
    for i in range(64): inmap[100+i]=A[0][i]; inmap[200+i]=A[1][i]; inmap[300+i]=B[0][i]; inmap[400+i]=B[1][i]
    mpr=reloc3(chunks,G,pr,inmap,7_000_000)
    cre=[mpr(a) for a in ReN[:64]]; cim=[mpr(a) for a in ImN[:64]]; css=[mpr(a) for a in SS[:64]]; cfail=mpr(failx)
    eo=neg4(G,A[2][:4])+[0]*60
    sg=A[0][63]; ZW=([G.NOT(sg)]+[sg]*63,one64,[1]+[0]*63); ZERO=(z64,one64,z64)
    pick3=lambda c,P1,P2:[muxw(G,c,P1[f],P2[f]) for f in range(3)]
    re=pick3(both,ZW,pick3(eqcase,(cre,css,eo),pick3(adom,D,M)))
    im=pick3(both,ZERO,pick3(eqcase,(cim,css,eo),pick3(adom,M,D)))
    fail=G.OR(G.OR(G.NOT(vA),G.NOT(vB)),G.OR(G.AND(eqcase,cfail),G.AND(G.NOT(both),G.AND(G.NOT(eqcase),G.OR(Dfail,Mfail)))))
    return re,im,fail


def build_instr15():
    G=Prog(4000); chunks=[]
    W=lambda b:[[b+64*f+i for i in range(64)] for f in range(6)]
    zw,lw,rw=W(100),W(600),W(1100)
    # equality over 384 bits
    neq=G.orred([G.XOR(lw[f][i],rw[f][i]) for f in range(6) for i in range(64)]); eq=G.NOT(neq)
    sL=lw[0][63]; sR=rw[0][63]
    negR=[[G.NOT(b) for b in rw[0]],rw[1],rw[2],[G.NOT(b) for b in rw[3]],rw[4],rw[5]]
    X=[[muxw(G,eq,zw[3*p+f],lw[3*p+f]) for f in range(3)] for p in range(2)]
    Y=[[muxw(G,eq,lw[3*p+f],negR[3*p+f]) for f in range(3)] for p in range(2)]
    da,fa=padd_c(G,X[0],Y[0]); db,fb=padd_c(G,X[1],Y[1]); fadd=G.OR(fa,fb)
    rre,rim,frec_raw=recip_c(G,chunks,da,db)
    both1=G.AND(sL,sR)
    wm=[muxw(G,both1,[rre,rim][p][f],[da,db][p][f]) for p in range(2) for f in range(3)]
    wm=[wm[0],wm[1],wm[2],wm[3],wm[4],wm[5]]
    (mre,mim),fmul_raw=pmul_c(G,([zw[0],zw[1],zw[2]],[zw[3],zw[4],zw[5]]),([wm[0],wm[1],wm[2]],[wm[3],wm[4],wm[5]]))
    ne=G.NOT(eq); mixed=G.AND(ne,G.XOR(sL,sR))
    frec=G.AND(G.AND(ne,both1),frec_raw); fmul=G.AND(ne,fmul_raw)
    fail=G.OR(G.OR(fadd,mixed),G.OR(frec,fmul))
    dw=[da[0],da[1],da[2],db[0],db[1],db[2]]; mw=[mre[0],mre[1],mre[2],mim[0],mim[1],mim[2]]
    zout=[muxw(G,eq,dw[f],mw[f]) for f in range(6)]
    chunks.append(np.array(G.code,dtype=np.int64)[:,:3].astype(np.int32))
    code=np.concatenate(chunks)
    return dict(code=code,zout=zout,fail=fail,size=max(7_000_000+pr.nxt,G.nxt)+16)


def pvalid(x,y,o): return 1<=y<=M64-1 and (o>>4)==0 and ((o&15)<=4 or (o&15)>=12)


def sord(o): v=o&15; return v-16 if v>=8 else v


def pref(X,Y):
    if not(pvalid(*X) and pvalid(*Y)): return None
    zX=X[0] in(0,M64); zY=Y[0] in(0,M64); Z=(0,1,0)
    if zX and zY: return Z
    if zY: return X
    if zX: return Y
    oX,oY=sord(X[2]),sord(Y[2])
    if oX>oY: return X
    if oY>oX: return Y
    n=ocv(X[0])*Y[1]+ocv(Y[0])*X[1]; dd=X[1]*Y[1]
    if abs(n)>=2**63 or dd>=M64: return None
    if n==0: return Z
    return (enc(n),dd,X[2])


def tref(A,B):
    if A[0] in(0,M64) or B[0] in(0,M64): return (0,1,0),False
    n=ocv(A[0])*ocv(B[0]); d=A[1]*B[1]; o=sord(A[2])+sord(B[2])
    if abs(n)>=2**63 or d>=M64 or abs(o)>4: return None,True
    return (enc(n),d,o&15),False


def mref(Z,W):
    allp=[Z[0],Z[1],W[0],W[1]]
    if not all(pvalid(*p) for p in allp): return None
    T=[tref(Z[0],W[0]),tref(Z[1],W[1]),tref(Z[0],W[1]),tref(Z[1],W[0])]
    if any(t[1] for t in T): return None
    T1,T2,T3,T4=[t[0] for t in T]
    nT2=(enc(-ocv(T2[0])),T2[1],T2[2])
    re=pref(T1,nT2); im=pref(T3,T4)
    return None if (re is None or im is None) else (re,im)


def ref15(z,L,R):
    eq=(L==R); sL=L[0]>>63; sR=R[0]>>63
    nR=(R[0]^M64,R[1],R[2],R[3]^M64,R[4],R[5])
    X,Y=(z,L) if eq else (L,nR)
    a=pref(X[:3],Y[:3]); b=pref(X[3:],Y[3:])
    if a is None or b is None: return None,'addfail'
    d=a+b
    if eq: return d,'add'
    if sL!=sR: return None,'mixed'
    if sL==0: w=d; tag='mul'
    else:
        r=rrec(d[:3],d[3:])
        if r is None: return None,'recipfail'
        w=r[0]+r[1]; tag='recip'
    m=mref((z[:3],z[3:]),(w[:3],w[3:]))
    if m is None: return None,'mulfail'
    return m[0]+m[1],tag


def exec15(z,L,R):
    mem=np.zeros(B15['size'],dtype=np.uint8); mem[1]=1
    for base,w in ((100,z),(600,L),(1100,R)):
        for f in range(6):
            for i in range(64): mem[base+64*f+i]=(w[f]>>i)&1
    lib.runbody(B15['code'].ctypes.data,len(B15['code']),mem.ctypes.data)
    out=tuple(sum(int(mem[B15['zout'][f][i]])<<i for i in range(64)) for f in range(6))
    return int(mem[B15['fail']]),out,bool(mem[0]==0 and mem[1]==1)


def cmp15(z,L,R):
    f,out,ok=exec15(z,L,R); ref,tag=ref15(z,L,R)
    return ok and ((f==1) if ref is None else (f==0 and out==ref)),tag,f


def machine15(prog,pool,z,maxc=20):
    pool=list(pool); ip=0; pend=None; cyc=0; mism=0; log=[]; ok01=True
    while ip<len(prog) and cyc<maxc:
        if pend is not None: pool[pend[0]]=pend[1]; pend=None
        Ls,Rs,WBs,CB=prog[ip]; L,R=pool[Ls],pool[Rs]
        f,out,ok=exec15(z,L,R); ok01&=bool(ok)
        ref,tag=ref15(z,L,R)
        good=(f==1) if ref is None else (f==0 and out==ref)
        mism+=(not good); log.append((tag,f))
        if f: w=pool[WBs]; pool[WBs]=(w[0]|1,)+tuple(w[1:]); ip=CB
        else: z=out; pend=(WBs,out); ip+=1
        cyc+=1
    if pend is not None: pool[pend[0]]=pend[1]
    return mism,cyc,log,ok01,z,pool


def rrec(A,B):
    if not(pvalid(*A) and pvalid(*B)): return None
    zA=A[0] in(0,M64); zB=B[0] in(0,M64); Z=(0,1,0)
    if zA and zB:
        return ((1 if A[0]==0 else enc(-1)),1,1),Z
    oa,ob=sord(A[2]),sord(B[2])
    def dom(Pp,neg):
        x,y,o=Pp
        if y>=2**63: return None
        n=y if (x>>63)==0 else -y
        if neg: n=-n
        return (enc(n),abs(ocv(x)),(-sord(o))&15)
    def minor(Pp,Q,neg):
        if Q[0] in(0,M64): return (0,1,0)
        x,y,o=Pp; xq,yq,oq=Q
        n=abs(ocv(xq))*y*y; d=abs(ocv(x))**2*yq; ord_=sord(oq)-2*sord(o)
        if n>=2**63 or d>=M64 or abs(ord_)>4: return None
        s=(1 if (xq>>63) else -1) if False else (-1 if (xq>>63) else 1)
        if neg: s=-s
        return (enc(s*n),d,ord_&15)
    if (not zA) and (not zB) and oa==ob:
        f,R1,I1,S2=refrec(ocv(A[0]),A[1],ocv(B[0]),B[1])
        if f: return None
        o=(-oa)&15
        return (enc(R1),S2,o),(enc(I1),S2,o)
    adom = zB or ((not zA) and oa>ob)
    if adom:
        D=dom(A,False); M=minor(A,B,True)
        if D is None or M is None: return None
        return D,M
    D=dom(B,True); M=minor(B,A,False)
    if D is None or M is None: return None
    return M,D
