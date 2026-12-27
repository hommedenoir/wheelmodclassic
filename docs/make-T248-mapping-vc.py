# Vice City T248 picture, made from WheelModCE's docs/T248-WheelModCE-mapping.png (3x scale of the original layout).
import sys, cv2, numpy as np
from PIL import Image, ImageDraw, ImageFont
S=3
src,dst=sys.argv[1],sys.argv[2]
a=cv2.imread(src); mask=np.zeros(a.shape[:2],np.uint8)
def R(x0,y0,x1,y1): cv2.rectangle(mask,(int(x0*S),int(y0*S)),(int(x1*S),int(y1*S)),255,-1)
R(262,10,422,46)                      # title
R(6,109,99,132)                       # L2
R(60,143,99,165)                      # L1
R(38,239,99,322)                      # D-pad block
R(4,324,99,347)                       # Share
R(558,143,652,165)                    # R1
R(558,201,610,225)                    # E+
R(522,272,610,296)                    # Cross
R(558,331,662,353)                    # Options
R(431,376,647,454)                    # legend box
out=cv2.inpaint(a,mask,9,cv2.INPAINT_TELEA)
img=Image.fromarray(out[:,:,::-1]); d=ImageDraw.Draw(img)
d.rounded_rectangle((432*S,377*S,646*S,453*S),radius=6*S,fill=(14,10,10),outline=(150,150,150),width=S)
NB='/usr/share/fonts/truetype/liberation/LiberationSansNarrow-Bold.ttf'
f=lambda s: ImageFont.truetype(NB,int(s*S))
WHITE=(232,228,228); RED=(222,24,36); BLUE=(70,165,225)
def T(x,y,txt,col,size=8.6,anchor='la'): d.text((x*S,y*S),txt,fill=col,font=f(size),anchor=anchor)
def right(x,y,a,b): T(x,y,a,WHITE,anchor='ra'); T(x,y+9,b,RED,anchor='ra')
def left(x,y,a,b):  T(x,y,a,WHITE); T(x,y+9,b,RED)
T(341,13,'GTA VICE CITY',(248,248,248),15.5,'ma'); T(341,31,'WHEELMODVC MAPPING',BLUE,11,'ma')
right(97,112,'[L2]','Fire / drive-by')
right(97,145,'[L1]  left paddle','Look left')
T(97,250,'[D-Up]',WHITE,anchor='ra');    T(97,259,'Next radio station',RED,anchor='ra')
T(97,269,'[D-Left]',WHITE,anchor='ra');  T(97,278,'Previous weapon',RED,anchor='ra')
T(97,288,'[D-Right]',WHITE,anchor='ra'); T(97,297,'Next weapon',RED,anchor='ra')
right(97,327,'[Share / Create]','Sub-mission')
left(562,145,'[R1]  right paddle','Look right')
left(562,204,'[E+]','not used')
left(526,276,'[Cross]','Handbrake')
left(562,334,'[Options]','Get in / out of a vehicle')
lines=[('Keyboard F7',' - wheel on / off'),
       ('Drive-by:',' hold a paddle, then press L2'),
       ('On foot:',' L2 = fire, D-pad = weapons'),
       ('Force feedback:',' FfbGain in WheelModVC.ini'),
       ('Change any button:',' WheelModVC.ini  [ButtonMap]')]
y=386
for a_,b_ in lines:
    T(444,y,a_,RED,8); w=d.textlength(a_,font=f(8))/S; T(444+w,y,b_,WHITE,8); y+=12.4
img.save(dst); print(img.size)
