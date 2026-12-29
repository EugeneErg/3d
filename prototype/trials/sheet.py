import sys; sys.path.insert(0,'.'); from picture import *
C={'g':(190,165,150),'v':(130,190,170),'i':(170,200,225),'r':(185,60,50),'s':(140,146,155)}; T=lambda s:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',s)
im=Image.new('RGB',(1500,1330),(236,238,241)); d=ImageDraw.Draw(im)
for x,(k,n) in enumerate([('r','Резина'),('s','Металл'),('g','Гранит'),('v','Стекло'),('i','Лёд')]):
    X=x*290+50; d.text((X+110,10),n,fill=(20,20,20),font=T(20))
    im.paste(draw('p'+k+'.off',C[k],H=400,cen=(0,.1 if k=='r' else .055,0),scale=1450 if k=='r' else 2300),(X,45))
    im.paste(draw('s'+k+'.off',C[k],H=360,cen=(0,.035,0),scale=2300),(X,460)); im.paste(draw('h'+k+'.off',C[k],H=440,cen=(0,.324,0),scale=500,turn=.5),(X,850))
for y,t in ((50,'Растянуть'),(465,'Сжать'),(850,'Ударить шаром 33 кг, 11 м/с')): d.text((10,y),t,fill=(90,90,90),font=T(17))
d.text((10,1298),'Черновик: один закон, у веществ разные только числа. Мелкие треугольники – раздробленное.',fill=(90,90,90),font=T(17)); im.save('sheet.png')
