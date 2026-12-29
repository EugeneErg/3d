"""Все опыты на одном листе: python3 sheet.py папка лист.png"""
import sys,os
from PIL import Image,ImageDraw,ImageFont
from picture import draw
D,out=sys.argv[1:3]; C={'g':(196,172,156),'v':(130,196,174),'i':(176,206,232),'r':(196,66,56),'s':(150,156,165)}; T=lambda s:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',s)
im=Image.new('RGB',(1510,1700),(236,238,241)); d=ImageDraw.Draw(im); at=lambda k:os.path.join(D,k+'.off')
for x,(k,n) in enumerate([('r','Резина'),('s','Металл'),('g','Гранит'),('v','Стекло'),('i','Лёд')]):
    X=x*290+50; d.text((X+105,10),n,fill=(20,20,20),font=T(20))
    for y,h,r,kw in ((45,400,'p',dict(middle=(0,.1 if k=='r' else .055,0),scale=1450 if k=='r' else 2300)),(455,360,'s',dict(middle=(0,.035,0),scale=2300)),(830,430,'h',dict(middle=(0,.324,0),scale=500)),(1260,430,'h',dict(middle=(0,.324,0),scale=500,turn=1.45,cut=True))):
        if os.path.exists(at(r+k)) and os.path.getsize(at(r+k)): im.paste(draw(at(r+k),C[k],H=h,apart=.12 if k in 'gvi' else 0,**kw),(X,y))
for y,t in ((48,'Растянуть'),(460,'Сжать'),(832,'Ударить: шар 33 кг, 11 м/с'),(1262,'Тот же удар в разрезе, шар летел слева')): d.text((10,y),t,fill=(90,90,90),font=T(16))
im.save(out)
