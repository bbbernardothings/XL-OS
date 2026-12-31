"""The BABY MONITOR's picture: baby.py 19_Sun.jpg XL_ART_H  (mixvlad/TarotCards, tarot/rider-waite/720px, scan after 2026-12-19: public domain). Adds A_BABY to xl_art.h."""
import os
import sys; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','firmware')); sys.dont_write_bytecode=True
from plates import *
from PIL import ImageDraw
x,y,w,h=112,612,352,206; W,H=234,137
b=clean(plate(sys.argv[1],(x,y,x+w,y+h),(W,H),'RWYS',fine=.26),8)
P=[(226,640),(250,622),(300,618),(335,634),(344,690),(330,714),(400,714),(455,708),(462,722),(400,740),(372,762),(352,800),(345,830),(278,830),(272,800),(225,832),(150,858),(112,858),(112,816),(150,816),(200,780),(240,738),(256,728),(222,722),(216,660)]
q=lambda P:[((a-x)*W/w,(c-y)*H/h) for a,c in P]
def mask(P):
    m=Image.new('1',(W,H)); ImageDraw.Draw(m).polygon(q(P),fill=1); return np.asarray(m)
b&=mask(P)
suit=mask([(262,738),(285,726),(312,718),(330,716),(425,716),(425,900),(172,900),(172,806),(200,784),(240,745)])
yy,xx=np.mgrid[0:H,0:W]
b&=~(suit&(yy%6<2))              # striped pyjamas
from xl_pack import pack
src,z=pack('A_BABY',np.packbits(b.ravel(),bitorder='little').tobytes(),W,H)
t=open(sys.argv[2]).read(); assert 'A_BABY' not in t
open(sys.argv[2],'w').write(t.rstrip('\n')+'\n'+src)
